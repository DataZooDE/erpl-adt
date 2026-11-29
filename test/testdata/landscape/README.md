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

`reference-overrides.xml` is a controlled reference matrix derived from the same
SAP-generated direct connection. SAP's `exportConJ` output is preserved in
`override-connections.txt`. It establishes these effective values:

- `server` alone replaces host and GUI port, retaining the central SNC identity.
- `msid` alone retains the explicitly inherited direct mode and host; SAP adds the
  message-server system name to its legacy output without changing the route.
- `sncname` alone replaces the partner name while retaining protection level 3.
- `mode=0` without a usable message-server route produces an empty legacy
  connection. The importer rejects this as unsupported message-server routing.

This supports per-attribute inheritance for these combinations. It does not
establish support for every possible routing or authentication combination.

`protection-input.xml` and `protection-connections.txt` record a controlled
protection-level conversion. SAP's converter emits no SNC settings for `sncop=-1`
and `sncop=0`. The importer accepts these partner-less entries as disabled SNC, requiring an
explicit ADT HTTP port. The converter normalizes 8 to 9, but the importer does not
assume this is portable across SAP clients: SNC levels other than 1, 2, 3 and 9
remain unsupported. This is not a Windows SAP Logon capture.

A second local converter probe with a partner name present retains that name for
-1 even without a protection level. The importer rejects this ambiguous case
instead of silently turning a potential SNC connection into Basic authentication.

The meaning of `sncop=0` is defined independently of retained name fields by the
[SAP UI Landscape Configuration Guide, 8.00 PL07, page 13](https://help.sap.com/doc/df5f752eb4004b2c9ecab769c9f71208/800.07/en-US/sap_ui_landscape_conf_guide.pdf):
0 disables SNC, while -1 is only described as deprecated compatibility behavior.
Therefore the importer respects an explicit 0 even if a reference retains its
central partner name; it does not generalize that rule to ambiguous -1 entries.
A regression covers the explicit reference override. This resolves the review's
proposed requirement to reject 0 plus a partner against the published format.
