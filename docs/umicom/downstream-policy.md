<!-- UmicomGTK downstream policy. Author: Sammy Hegab, Umicom Foundation. -->

# UmicomGTK source, build and release policy

**Author:** Sammy Hegab, Umicom Foundation  
**Status:** Downstream project policy and release acceptance requirements  
**Reviewed:** 8 December 2026

UmicomGTK is the proposed Umicom-maintained downstream of GTK. Its purpose is to maintain reviewed toolkit corrections and extensions, while Umicom Framework provides the native C23 tools that build, verify and deploy the selected toolkit.

The intended repository is `umicom-foundation/UmicomGTK`. This document does not establish that the remote repository has been created or that any source has been published there. The existing GTK checkout and its history remain the starting point. These requirements describe the downstream contract; individual capabilities must be checked against the native workflow implementation and its test results.

## Source ownership

| Project or artifact | Ownership |
|---|---|
| UmicomGTK | Complete GTK source history, direct toolkit changes, downstream tests, source policy and compatibility decisions. |
| Umicom Framework | Native CLI and reusable build/process/filesystem services; selection of an exact source revision or runtime artifact; build recipes; runtime verification; GTK adapters and application staging. |
| Umicom Applications | Applications that consume Framework and the selected runtime. Applications do not maintain independent GTK source overrides. |
| Release artifacts | Built runtime, development files where provided, corresponding source, licence material and provenance. These are distribution outputs rather than source-tree build directories. |

The active GTK source has one owner: the UmicomGTK checkout at the selected committed revision. Framework must not copy an older whole-file override over that source during the native workflow. Previously supplied override files may remain as inactive historical material for comparison, but they are not a second source of build input.

Toolkit changes belong in this source tree. Framework widgets, composition and application behaviour that can use public GTK interfaces belong in Framework. This keeps changes to GTK internals focused and allows applications to share the same native integration.

## Baseline and initial checkout

The reviewed upstream baseline is GTK 4.24.2:

```text
2938ffc815387baf7c7894dfe6e345fa35761eaf
```

The initial downstream seed revision to verify in the existing local checkout is:

```text
a7c1bbe472d7c05f5412dd0b78bd023e38d71d28
```

The seed revision identifies the existing media-source cleanup. It is a starting-point record, not a release certification or a substitute for checking the actual checkout. The existing change in `gtk/media/gtkgstmediafile.c` must be preserved and reviewed as part of the selected source revision. The original inactive statement and its explanatory comments remain available for comparison.

The established Windows source location is:

```text
C:\umicom\UmicomGTK\src\gtk
```

This is a workspace default, not a mandatory installation location. Source selection must be explicit or discovered through the Framework workspace configuration. Build output and the private runtime belong outside the source checkout.

### Selecting a build revision

The native workflow builds a clean, committed `HEAD`. Before a new source build, it must establish the source identity and ensure that tracked modifications or relevant untracked source files will not be silently omitted. New policy files and C changes should be reviewed and committed before that build is requested.

The workflow should verify the expected upstream baseline against the selected history, record the full downstream commit, and record the complete source actually built. An arbitrary short revision string or the GTK version alone does not establish source identity. A build using additional downstream commits must record the new complete revision rather than continuing to identify itself only by the seed revision above.

The native workflow must preserve the developer's checkout. It must not reset changes, clean untracked files, switch branches automatically or replay a historical override to make the tree match an earlier recipe. If inputs require review, it should stop with an explanation of the mismatch.

## Repository arrangement

The intended remote arrangement is:

| Remote | Intended purpose |
|---|---|
| `origin` | Umicom-controlled downstream repository, proposed as `https://github.com/umicom-foundation/UmicomGTK.git`. |
| `upstream` | GNOME GTK source used for fetching and reviewing upstream changes. The canonical source is `https://gitlab.gnome.org/GNOME/gtk.git`. |

Creating the downstream repository and configuring these remotes are separate repository-management actions. This policy file does not perform them. Existing branches and history should be retained when establishing the downstream. No push to GNOME is required to maintain Umicom's own changes.

Framework should select an exact downstream commit or a verified release artifact. A moving branch name alone is insufficient for a reproducible release. If the upstream repository advances, an existing Framework dependency selection must not change silently.

## Implementation languages and existing build dependencies

New Umicom workflow logic and reusable toolkit functionality are implemented in C23, with Assembly where a specific native requirement justifies it. The native CLI owns stage selection, process arguments, environment handling, diagnostics, provenance and deployment decisions. New PowerShell, Python or shell-script implementations must not be introduced for those responsibilities.

The inherited GTK source and its existing build tools are preserved. The reviewed GTK baseline specifies a C11-compatible compiler, Python 3, Meson and Ninja. Its build also invokes existing Python generators. A native C23 controller can invoke these established tools without introducing another Umicom scripting layer, but doing so does not remove Python from GTK's source-build dependencies.

Removing every non-C/Assembly build dependency would be a separate port. It would have to replace and validate the required generators, configuration checks, resource handling, installation rules and tests. The native workflow must report its actual tools and prerequisites accurately. GTK's original C11 build settings are retained unless a separately reviewed change establishes that a different setting is supported.

The command-line shell used to launch the compiled Umicom executable is an interactive environment. Product functionality and workflow decisions reside in native code.

## Native workflow and state

The native workflow should provide a clear progression through input inspection, build planning, configuration, compilation, installation into a private prefix, runtime verification, testing and packaging. Reuse the Framework's existing process and build services for these stages.

Each stage should retain the executable, individual arguments, working directory, relevant environment choices, exit status and diagnostic log. A failed stage must not be reported as complete because it produced a file or printed a progress message. Resume decisions must compare the selected source, build options and dependencies with the recorded state.

The controller should launch tools with argument arrays and explicit paths. CMake cache path values must use normalised forward slashes and appropriate `FILEPATH` or `PATH` types. Paths containing spaces must remain single arguments. Native filesystem access can use the platform's ordinary path representation.

Build output, runtime staging and source preparation must be isolated from the original source and package-managed MSYS2 installation. The active private runtime should come from a coherent compiler/dependency environment. Changed inputs need a reviewed rebuild or separate workspace; the workflow must not overwrite unrelated source or installation trees to force reuse.

A completed runtime may be consumed by Framework after its identity and required files have been verified. Adopting an existing runtime must not fabricate a new build history: its earlier source and build receipt remain the record of how it was produced.

## Extensions and binary compatibility

The initial downstream preserves GTK's established API and ABI. Retain conventional GTK headers, the `gtk4` pkg-config identity and the Windows `libgtk-4-1.dll` name while that compatibility is maintained. UmicomGTK is the downstream project identity; renaming the project does not by itself require changing those interfaces.

New downstream APIs should use distinct Umicom names and explicitly documented capabilities. Applications that require an added capability must declare and verify it. A plain GTK version comparison cannot prove that a downstream extension is present.

Changes to exported symbols, public data layout, ownership rules or observable semantics require compatibility review. If an ABI break becomes necessary, it needs a distinct compatibility boundary, rebuilt consumers and a deployment plan. Renaming only the DLL does not resolve type, symbol or dependency conflicts.

Prefer one coherent GTK stack in each application process. Stock MSYS2 GTK and UmicomGTK may remain installed in separate directories and be used by separate applications. Do not replace the MSYS2 package-managed DLL to make every application use the downstream implicitly.

On Windows, deployment must account for dependent DLL resolution as well as the top-level GTK DLL. Verify the selected loaded DLL path and its identity. A full path to GTK alone does not establish that all its dependencies came from the intended runtime.

## Upstream changes

Upstream remains a source of fixes and features. New upstream revisions should be fetched, reviewed and integrated into Umicom's source history deliberately. The downstream is not required to accept every upstream change or publish every downstream feature upstream.

For each upstream update, review the downstream changes against the new baseline, preserve the original comments and documented historical logic, and rerun the relevant regression checks. Keep a change record stating which fixes are still downstream-specific and which are now included in the reviewed upstream baseline. Once an upstream fix is incorporated, avoid applying a second active implementation of the same correction.

Published releases should retain their exact source and build records so an earlier runtime remains reproducible and available for comparison. A release update should create a new reviewed runtime artifact instead of modifying a previously published artifact in place.

## Release acceptance

A release record should identify the exact upstream baseline, downstream commit, compiler/toolchain, platform and architecture, configuration options, dependencies, and hashes of the distributed runtime and source artifacts. Reproducibility means these inputs are retained; it does not imply byte-for-byte identical output unless that property was separately tested.

Before a Windows release is described as qualified, retain evidence for:

- Configuration, compilation and installation completing with checked exit statuses.
- GTK headers, import libraries and loaded DLL belonging to the intended build.
- Relevant upstream tests and downstream regression tests completing, with failures and skips distinguished.
- Multiple application windows and text input, including the Windows input method where applicable.
- Media open, rapid close before playback, ordinary play/pause and teardown using the selected GStreamer runtime.
- Application staging and package contents matching the selected GTK runtime and required resources.
- Execution from an extracted or installed package, independently of the development workspace.

Compiler success or a version probe alone does not qualify all GUI behaviour. GTK runtime packages and Framework developer SDKs have different contents; a runtime archive should not be labelled a complete development SDK unless headers, import libraries, usable package metadata and the necessary development dependencies are provided and tested.

## Source and licence distribution

Preserve upstream copyright notices, licence headers, `COPYING` and additional applicable licence files. The reviewed GTK README declares LGPL-2.1-or-later and identifies some separately licensed source directories. The existing `COPYING` text is retained as received; it must not be replaced by Framework's licence.

Distribute the corresponding modified library source and applicable notices with the runtime release arrangement, and preserve recipients' applicable rights to modify and relink the library. Include the source and build information needed to identify and reproduce the shipped downstream. Dependency notices and source obligations also need to be covered by the distribution process. Maintaining a downstream does not require submitting its changes to GNOME.

## Primary references

- [Reviewed GTK README and build prerequisites](https://github.com/GNOME/gtk/blob/2938ffc815387baf7c7894dfe6e345fa35761eaf/README.md).
- [Reviewed GTK build definition](https://github.com/GNOME/gtk/blob/2938ffc815387baf7c7894dfe6e345fa35761eaf/meson.build).
- [Reviewed GTK COPYING](https://github.com/GNOME/gtk/blob/2938ffc815387baf7c7894dfe6e345fa35761eaf/COPYING).
- [GTK build documentation](https://docs.gtk.org/gtk4/building.html).
- [Meson implementation and installation prerequisites](https://mesonbuild.com/Getting-meson.html).
- [GTK version compatibility check](https://docs.gtk.org/gtk4/func.check_version.html).
- [GTK application distribution on Windows](https://www.gtk.org/docs/installations/windows/).
- [Windows DLL search order](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order).
- [GNU LGPL 2.1 text](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html).
