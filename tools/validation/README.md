# Local validation

From an activated ESP-IDF 6.0.3 shell at the repository root, run:

~~~powershell
./tools/validation/validate.ps1 -Mode Quick
./tools/validation/validate.ps1 -Mode Development
./tools/validation/validate.ps1 -Mode Release
~~~

| Mode | Coverage |
|---|---|
| Quick | Framework tests, Python syntax, dependency lock, existing Python suite and both JavaScript tests |
| Development | Quick plus all eleven native suites used by CI |
| Release | Development plus synthetic replay, billion-pair noise and clean LAN, VPN and Maintenance builds |

Use MSYS2 UCRT64 GCC and Node for the corresponding suites. Release needs the existing offline managed components and SDK. Historical IQ comparison, private rollback archive checks and physical acceptance remain separately invoked using their existing procedures and explicit inputs. CI still executes every prior test and all three profiles.

The wrapper stops at the first failure. Each invocation saves a JSON summary with command, exit code, duration, result and log location under ignored build/validation/<run-id>/. Failure summaries contain up to 20 lines from the relevant log. Output is local because diagnostics can contain private information. Firmware builds use distinct directories under each run and the existing profile builder, which preserves its original default output naming. The builder checks LF bytes for the embedded dashboard and validates the existing dependency lock and resolved profile.

Only syntax, standalone lock and JavaScript checks are eligible for reuse. Their keys hash relevant input content, wrapper, executable/runtime files and environment. Python uses isolated standard-library execution. Missing or unreadable inputs disable reuse. The wrapper checks the key again after execution. A changed input invalidates the result. Native and Python regression suites and builds always execute because external compiler, runtime and SDK dependencies cannot be completely identified by the lightweight key. Use -Fresh to execute all selected checks and refresh eligible results. No historical CI result is imported into the cache.

Historical control: commit 60527982e33f6a9f7529c2baff4242a90e3945b1, GitHub Actions run 119 (50692802016), verified successful. This is baseline evidence only. New changes require their own validation.
