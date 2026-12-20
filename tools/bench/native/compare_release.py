"""Offline comparison against the v1.0.0 decoder. Only aggregate counts leave memory."""
import argparse
import re
import subprocess
import tempfile
from pathlib import Path

import stream_compare as stream
from unified import require, sources

RELEASE = '382ff8bd52d515e2c5f29a3bf09f5a635f98e3ab'


def encoder(work, control):
    path = 'components/remote_beast/remote_beast.c'
    source = (subprocess.check_output(['git', 'show', RELEASE + ':' + path],
                                      cwd=stream.ROOT).decode() if control else
              (stream.ROOT / path).read_text(encoding='utf8'))
    function = re.search(r'^static size_t encode\(.*?^\}', source, re.M | re.S)
    require(function, 'missing production encoder')
    stem = 'released' if control else 'candidate'
    src = work / (stem + '.c')
    exe = work / (stem + '.exe')
    src.write_text(r"""
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define CONFIG_ADSBIN_MLAT_EXPERIMENTAL 1
typedef struct { uint8_t len_bytes, data[14]; uint64_t beast_ticks; bool beast_clock_valid; } modes_frame_t;
static bool remote_beast_mlat_enabled(void) { return true; }
""" + function[0] + r"""
int main(void) {
    unsigned long long pair;
    unsigned len;
    while (scanf("%llu %u", &pair, &len) == 2) {
        if (len != 7 && len != 14) return 1;
        modes_frame_t f = {.len_bytes=len, .beast_ticks=(pair*6)&0xffffffffffffULL,
                           .beast_clock_valid=true};
        for (unsigned i=0; i<len; ++i)
            if (scanf("%2hhx", &f.data[i]) != 1) return 2;
        uint8_t buf[44];
        size_t n=encode(&f,buf,sizeof(buf));
        if (!n) return 3;
        for (size_t i=0; i<n; ++i) printf("%02x",buf[i]);
        puts("");
    }
    return 0;
}
""", encoding='utf8')
    subprocess.run(['gcc', '-std=c11', '-O2', str(src), '-o', str(exe)], check=True)
    return exe


def encoded(exe, events):
    data = ''.join(f'{pair} {len(word)} {word.hex()}\n' for pair, (word, *_) in events)
    lines = subprocess.check_output([str(exe)], input=data, text=True).splitlines()
    require(len(lines) == len(events), 'short encode')
    return lines


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('manifest', type=Path)
    captures = sources(parser.parse_args().manifest)
    print('Four checksums verified', flush=True)
    stream.BASE = RELEASE
    total = 0
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        decoders = [stream.compile_one(work, name) for name in ('B0', 'control')]
        encoders = [encoder(work, control) for control in (True, False)]
        for i, (path, _) in enumerate(captures, 1):
            # The native probe checks the 48-bit clock on every emission.
            before, after = [list(stream.replay(exe, path)[0].items()) for exe in decoders]
            require(before == after, 'ordered event mismatch')
            require(encoded(encoders[0], before) == encoded(encoders[1], after),
                    'encoded Beast mismatch')
            total += len(after)
            print('Recording', i, len(after), 'matched', flush=True)
    require(total == 9932, 'unexpected corpus total')
    print(total, 'ordered events, timestamps and encoded frames matched')


if __name__ == '__main__':
    main()
