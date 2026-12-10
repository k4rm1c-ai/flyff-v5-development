# Original Studio native acceptance source archive ? 2026-12-10

This archive preserves the **exact successful native fixture source files** from
the acceptance run against Studio commit cb98adb052ecdcfb9c5d1b38e07a75a7049fd65d.
It does not modify or deploy the game. The native acceptance count was 192,
including the earlier 170 checks plus 18 registry loader and four CoreJson gate
checks. Full connected native acceptance and final sign-off remain pending.

## Inputs and reproduction

- Keep the original runtime and the separately retained local evidence
  directory Build/Checks/studio-native-accept-20261210. Binary fixture inputs
  (models, textures, resources, legacy SDK headers) are not distributed in Git.
- The manifest lists every required external fixture file, the 37 source file
  fingerprints and 26 native runtime source fingerprints. The copied native
  functions are pinned to the actual installed source revision, which may
  differ from the checkout. Do not silently substitute another revision.
- Run the following from the archive folder, substituting actual local paths.
  Verification is read-only. The optional output operation creates a new
  fixture directory, refusing an existing destination or an insufficient
  disk reserve.

    python -B prepare_fixture.py --runtime-root "<original runtime>" --evidence-root "<retained native evidence directory>" --verify-only

    python -B prepare_fixture.py --runtime-root "<original runtime>" --evidence-root "<retained native evidence directory>" --output "<new isolated output>"

- Use a Visual Studio x86 developer command prompt (v143, toolset 14.44 was
  verified), current Windows SDK and system D3DX9 runtime. In the prepared
  output, set QA to that directory and ORIGINAL to the verified runtime.
  Do not compile while another project is building. Keep one test/compile
  worker and at least 12 GiB free. These are manual, isolated fixture recipes,
  not production build/deployment instructions.

The exact successful native compile flags for the first six executables were
as follows (replace SOURCE with the listed source filename, OUTPUT with its
basename, and execute from the indicated working directory):

    cl /nologo /EHsc /std:c++17 /W3 /O1 /D_CRT_SECURE_NO_WARNINGS /source-charset:.949 /execution-charset:.949 /I"%QA%\d3dx-headers" SOURCE /Fo"OUTPUT.obj" /Fe"OUTPUT.exe" /link /INCREMENTAL:NO d3d9.lib user32.lib

Run one fixture at a time from its own directory. Expected results:

| Working directory within QA | Source file | Passing checks |
|---|---|---:|
| . | native_fixture.cpp | 49 |
| . | native_ui_fixture.cpp | 37 |
| ui-candidate | native_ui_fixture.cpp | 40 |
| modal-overlap-review | native_ui_fixture.cpp | 37 |
| replacement-native | native_fixture.cpp | 7 |
| native-registry-loader | registry_probe.cpp | 18 |

The renderer probe creates D3D9 reference images in the isolated output; no
actual game is started. The model/UI/registry source-seam probes substitute
documented fixture adapters for the full game resource manager, scanner
defines, controls and transport. Do not treat these results as connected
acceptance.

For the CoreJson probe, compile within registration-corejson using the pinned
bridge source and native vendor headers from the verified runtime:

    cl /nologo /EHsc /std:c++17 /O1 /MT /I"%ORIGINAL%\Source\Program\_Common" /I"%ORIGINAL%\Source\Program\_Common\CoreJsonVendor" probe.cpp "%ORIGINAL%\Source\Program\_Common\CoreJsonBridge.cpp" /Fe:probe.exe /link /INCREMENTAL:NO

Run the resulting probe from registration-corejson/fixture, once with argument
949 and once with 1252. Both English alias settings must pass for each
codepage and the four row counts must match fixture-manifest.json.
The probe does not execute SQL, start the game or generate a full startup
receipt.

## Recovery and activation policy

The original, verified Studio deployment remains the current development
candidate. All original live activation, source review and rollback ZIPs,
unredacted reports, fixture executables, logs and raw evidence stay in the
local checkpoint tree. The sanitized acceptance summary in
ProjectDocs/BackupReview/20261210-original-studio-acceptance.json records their
source report hashes and verified outcomes. Restore or compare by exact hash,
never overwrite an active runtime or blindly replace the retained legacy
backend. The full 34-suite Studio regression and 17 live checks passed
before this source-only archive was made. The new preparation script verifies
and copies pins; it does not claim a new native execution.

The verified overlap repair is review-only, not deployed. Legacy partial-alpha
rendering is depth/order dependent. Candidate object 792 remains unreserved.
The dedicated local-only QA SQL instance is not yet created. No SQL schema
exports, account data, credentials, configuration, database backup, installer,
compiled executable, or machine-specific setup/rollback automation is part of
this commit. Connected acceptance and owner final sign-off remain required
before V5 gameplay development resumes.
