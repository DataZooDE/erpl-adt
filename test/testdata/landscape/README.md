# Landscape fixture provenance

These fixtures describe controlled local test connections. They contain no
passwords, private keys or enterprise connection data.

`sapgui-java-780-direct.xml` was emitted by the installed SAP GUI for Java
7.80 rev 10 converter on 2026-11-29. A controlled localhost:3200 connection
was exported to the legacy Java connection format, then imported into a new
empty landscape. This verifies SAP-generated serialization, not a captured
enterprise landscape or a GUI login.

`reference-input.xml` adds a controlled `Reference` service and workspace item
to that generated file. `reference-connections.txt` is the SAP converter's
`exportConJ` output for this input. The reference inherits localhost:3200 and
DEVELOPER while overriding client to 040 and language to DE. The importer test
compares the same effective settings. Client 040 is a fixture value; the local
A4H live acceptance uses the direct connection in client 001 instead.

Commands (with an isolated Java `user.home` and headless mode):

```text
GuiStartS.jar convert exportConJ controlled.xml connections tree.xml
GuiStartS.jar convert create empty.xml
GuiStartS.jar convert importConJ connections tree.xml empty.xml regenerated.xml
GuiStartS.jar convert exportConJ reference-input.xml reference-connections reference-tree.xml
```

All inputs and output paths were under a temporary test directory. Existing SAP
GUI settings were not changed. SAP software is not included in these fixtures.
