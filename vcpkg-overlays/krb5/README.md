This overlay preserves the krb5 1.22.1 port from the repository's pinned vcpkg
baseline `11bbc873e00e9e58d4e9dffb30b7a5493a030e0b`, adding MIT's upstream macOS
CCAPI fork-safety correction `e7a22fc32d` and the upstream Autoconf 2.72
compatibility correction `b7290e0cab5` used by the current vcpkg port. The source archive remains SHA-512
verified by the inherited port. The patch applies to that exact release source.

macOS links MIT statically and accesses native KCM/XCACHE credentials through
MIT's API: cache bridge. Apple GSS.framework is not a fallback. CI verifies the
binary's imports, and the installed upstream NOTICE is included in macOS archives
and wheels. Native cache switching/renewal and real SAP acceptance remain required.

Upstream patch: https://github.com/krb5/krb5/commit/e7a22fc32d
The vcpkg port files retain the license in ../LICENSE.txt.
