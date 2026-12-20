"""Local validation orchestration. CI remains the authoritative merge gate."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
import uuid

ROOT = Path(__file__).resolve().parents[2]
CACHE = ROOT / 'build' / 'validation'
NATIVE = ('crc', 'demod', 'scanner', 'usb', 'storage', 'stream', 'unified',
          'position', 'receiver', 'policy', 'beast')


def plan(mode):
    tasks = [
        ('framework', [sys.executable, 'tools/validation/test_validate.py']),
        ('syntax', [sys.executable, '-I', '-S', '-m', 'compileall', '-f', '-q', 'tools/bench']),
        ('lock', [sys.executable, '-I', '-S', 'tools/validation/check_release_lock.py']),
        ('python', [sys.executable, '-m', 'unittest', 'discover', '-s',
                    'tools/bench/tests', '-p', 'test_*.py', '-v']),
    ]
    if mode != 'Quick':
        tasks += [(name, [sys.executable, f'tools/bench/native/run_{name}_tests.py'])
                  for name in NATIVE]
    tasks += [(name, ['node', f'tools/bench/native/test_{name}.js'])
              for name in ('rf_window', 'public_map')]
    if mode == 'Release':
        tasks += [('synthetic', [sys.executable, 'tools/bench/native/replay_iq.py', '--self-test']),
                  ('noise', [sys.executable, 'tools/bench/native/run_stream_tests.py', '--noise'])]
        tasks += [('build-' + profile, []) for profile in ('lan', 'vpn', 'maintenance')]
    return tasks


def fingerprint(paths, context):
    """Hash contents, paths, additions and deletions. Fail closed on unreadable inputs."""
    digest = hashlib.sha256(json.dumps(context, sort_keys=True).encode())
    for root in sorted(set(map(Path, paths))):
        if not root.exists():
            raise FileNotFoundError(root)
        files = [root] if root.is_file() else sorted(root.rglob('*'))
        for path in files:
            if '.git' in path.parts or ('__pycache__' in path.parts and ROOT in path.parents):
                continue
            if path.is_symlink():
                raise ValueError('symlink input')
            if path.is_file():
                digest.update(str(path).encode() + b'\0')
                with path.open('rb') as stream:
                    digest.update(hashlib.file_digest(stream, 'sha256').digest())
    return digest.hexdigest()


def task_key(name):
    """Reuse only checks with bounded, known inputs and isolated runtimes."""
    common = [Path(__file__), ROOT / 'tools/validation/validate.ps1']
    context = {'environment': dict(os.environ), 'root': str(ROOT)}
    if name in ('rf_window', 'public_map'):
        if os.environ.get('NODE_OPTIONS') or os.environ.get('NODE_PATH'):
            return None
        node = shutil.which('node')
        if not node or os.name != 'nt':
            return None
        runtime = [Path(node)] + list(Path(node).parent.glob('*.dll'))
        return fingerprint(common + runtime + [ ROOT / 'components/web_ui/index.html',
                           ROOT / f'tools/bench/native/test_{name}.js'], context)
    if name not in ('syntax', 'lock'):
        return None
    # -I -S excludes site packages and external PYTHONPATH. Include the
    # interpreter, runtime libraries, and standard library used by these checks.
    base = Path(sys.base_prefix)
    if not (base / 'Lib').is_dir():
        return None
    paths = common + [Path(sys.executable)] + list(base.glob('*.dll'))
    paths += [p for p in (base / 'Lib').iterdir() if p.name != 'site-packages']
    if (base / 'DLLs').exists():
        paths.append(base / 'DLLs')
    paths += [base / 'python.exe'] if (base / 'python.exe').exists() else []
    if name == 'syntax':
        paths.append(ROOT / 'tools/bench')
    else:
        paths += [ROOT / 'dependencies.lock', ROOT / 'tools/validation/check_release_lock.py']
    return fingerprint(paths, context)


def safe_key(name):
    try:
        return task_key(name)
    except (OSError, ValueError):
        return None


def run_task(name, command, directory, key=None, fresh=False):
    record = CACHE / (name + '.json')
    if key and not fresh:
        try:
            saved = json.loads(record.read_text())
            if (saved['key'] == key and saved['exit'] == 0 and saved['command'] == command):
                return dict(saved, status='reused', seconds=0)
        except (OSError, ValueError, KeyError, TypeError):
            pass
    log = directory / (name + '.log')
    start = time.monotonic()
    with log.open('wb') as output:
        try:
            code = subprocess.run(command, cwd=ROOT, stdout=output,
                                  stderr=subprocess.STDOUT).returncode
        except OSError as error:
            output.write(str(error).encode())
            code = 1
    result = dict(name=name, command=command, key=key, exit=code,
                  status='passed' if code == 0 else 'failed',
                  seconds=round(time.monotonic()-start, 2), log=str(log))
    # Full logs stay local. The summary contains only a bounded failure tail.
    if code:
        failure_log = log
        if name.startswith('build-'):
            for suffix in ('.check', '.log'):
                candidate = directory / ('profile-' + name[6:] + suffix)
                if candidate.exists():
                    failure_log = candidate
                    break
        result['failure_log'] = str(failure_log)
        with failure_log.open('rb') as output:
            output.seek(max(0, failure_log.stat().st_size - 8192))
            data = output.read()
            encoding = 'utf-16-le' if b'\x00' in data[:100] else 'utf8'
            result['failure_tail'] = data.decode(encoding, errors='replace').splitlines()[-20:]
    if key and safe_key(name) != key:
        result.update(exit=1, status='inputs changed', key=None)
    (directory / (name + '.json')).write_text(json.dumps(result, indent=2))
    # Publish only after verifying inputs stayed stable.
    record_tmp = CACHE / (name + '.' + uuid.uuid4().hex + '.tmp')
    record_tmp.write_text(json.dumps(result))
    os.replace(record_tmp, record)
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('mode', choices=['Quick','Development','Release'])
    parser.add_argument('--fresh', action='store_true')
    args = parser.parse_args()
    directory = CACHE / uuid.uuid4().hex
    directory.mkdir(parents=True)
    results = []
    for name, command in plan(args.mode):
        if name.startswith('build-'):
            command = ['powershell.exe', '-NoProfile', '-File',
                       'tools/validation/build_hardening.ps1', name[6:],
                       '-BuildPrefix', str(directory.relative_to(ROOT) / 'profile')]
        eligible = safe_key(name)
        result = run_task(name, command, directory, eligible, args.fresh)
        results.append(result)
        (directory / 'summary.json').write_text(json.dumps(results, indent=2))
        print(name, result['status'], result['seconds'], 's', flush=True)
        if result['exit']:
            print('Failure details:', directory / 'summary.json')
            return 1
    print('Results:', directory / 'summary.json')
    return 0


if __name__ == '__main__':
    sys.exit(main())
