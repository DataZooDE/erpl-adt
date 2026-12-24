#!/usr/bin/env python3
"""Build (or remove) a demo BW data flow on the local A4H trial:

    DataSource ZERPL_DS_SALES (file) > transformation + DTP > ADSO ZERPL_SAL
      > CompositeProvider ZERPL_HCPR > query ZERPL_Q_SALES, all in InfoArea ZERPL_LINEAGE.

    create_lineage_flow.py create|cleanup|status

Creating is idempotent: what exists is kept. No data is loaded. Connection: SAP_HOST, SAP_PORT, SAP_USER,
SAP_CLIENT, SAP_PASSWORD, or the .adt.creds file of the working directory. ERPL_ADT_BINARY names the CLI.
A refused logon ends the run at once: repeating it can lock the user.

The BW objects are made by a console class (zcl_erpl_lineage_flow) that is written, run and deleted again;
the query is saved through the BW Modeling REST service, which also checks and activates it.
"""
from __future__ import annotations

import base64
import hashlib
import http.cookiejar
import json
import os
import re
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request
from pathlib import Path
from xml.sax.saxutils import quoteattr

CLASS = "ZCL_ERPL_LINEAGE_FLOW"
CLASS_URI = "/sap/bc/adt/oo/classes/zcl_erpl_lineage_flow"
AREA, ADSO, HCPR, QUERY = "ZERPL_LINEAGE", "ZERPL_SAL", "ZERPL_HCPR", "ZERPL_Q_SALES"
ROWS = ["0D_NW_SOLD", "0D_NW_PROD", "0CALDAY", "0CURRENCY"]  # customer, material, day, currency
AMOUNT = "0D_NW_NETV"
QUERY_MIME = "application/vnd.sap.bw.modeling.query-v1_10_0+xml"


def settings() -> dict[str, str]:
    creds = {}
    if "SAP_PASSWORD" not in os.environ and Path(".adt.creds").is_file():
        creds = json.loads(Path(".adt.creds").read_text())
    defaults = {"host": "localhost", "port": 50000, "user": "DEVELOPER", "client": "001", "password": None}
    result = {k: str(os.environ.get(f"SAP_{k.upper()}") or creds.get(k) or v or "") for k, v in defaults.items()}
    if not result["password"]:
        sys.exit("SAP_PASSWORD is not set and there is no .adt.creds in the working directory")
    return result


class Cli:
    def __init__(self, cfg: dict[str, str]):
        binary = os.environ.get("ERPL_ADT_BINARY", "erpl-adt")
        self.base = [binary, "--host", cfg["host"], "--port", cfg["port"], "--user", cfg["user"],
                     "--client", cfg["client"], "--password-env", "SAP_PASSWORD"]
        self.env = dict(os.environ, SAP_PASSWORD=cfg["password"])

    def run(self, *args: str, check: bool = True) -> subprocess.CompletedProcess:
        r = subprocess.run([*self.base, *args], capture_output=True, text=True, env=self.env, timeout=590)
        # 1: logon or connection failed; nothing may be tried again
        if r.returncode == 1 or "HTTP 401" in r.stderr:
            sys.exit(f"logon or connection failed, not trying again:\n{r.stderr}")
        if check and r.returncode != 0:
            sys.exit(f"erpl-adt {' '.join(args[:3])} failed ({r.returncode}):\n{r.stdout}{r.stderr}")
        return r


def run_abap(cli: Cli, mode: str) -> bool:
    """Write the console class for `mode`, run it, delete it. True if no step failed."""
    source = (Path(__file__).parent / f"{CLASS.lower()}.clas.abap").read_text().replace("__MODE__", mode)
    created = cli.run("object", "create", "--type", "CLAS/OC", "--name", CLASS, "--package", "$TMP",
                      "--description", "erpl-adt lineage demo flow", check=False)
    if created.returncode != 0 and "exist" not in created.stderr.lower():
        sys.exit(f"class {CLASS} not created:\n{created.stderr}")
    try:
        with tempfile.NamedTemporaryFile("w", suffix=".abap") as f:
            f.write(source)
            f.flush()
            cli.run("source", "write", CLASS, "--type", "CLAS", "--file", f.name, "--activate")
        out = cli.run("object", "run", CLASS).stdout
        print(out, end="")
        return "FLOW END" in out and "FLOW FAILED" not in out
    finally:
        cli.run("object", "delete", CLASS_URI, check=False)


def uid(*parts: str) -> str:
    """BW's 25 character id of a query element, made from the names so that saving again replaces the query."""
    digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    n, out = int.from_bytes(hashlib.sha256("/".join(("ERPL",) + parts).encode()).digest()[:16], "big"), ""
    for _ in range(25):
        n, r = divmod(n, 36)
        out = digits[r] + out
    return out


def el(tag: str, *children: str, **attrs) -> str:
    kind = attrs.pop("xsi_type", None)
    head = f"Qry:{tag}" + (f' xsi:type="Qry:{kind}"' if kind else "")
    head += "".join(f" {k.rstrip('_')}={quoteattr(str(v).lower() if isinstance(v, bool) else str(v))}"
                    for k, v in attrs.items())
    return f"<{head}>{''.join(children)}</Qry:{tag}>" if children else f"<{head}/>"


def hint(value: str, kind: str) -> str:
    return el("defaultHint", el("value", value), el("type", kind))


def characteristic(iobj: str, position: int) -> str:
    return el(
        "rows", hint(iobj, "InfoObject"), el("planning", default=True),
        el("readMode", default=True, type="masterdata"), el("f4accessVariables", default=True),
        el("f4accessNavigation", default=True), el("refreshVariables", default=True),
        el("attributeSelection", xsi_type="AttributeSelection", id=uid(iobj)),
        el("description", default=True, value=iobj), el("valuePresentation", default=True),
        el("displayLevel", default=False, type="Normal"), el("resultPresentation", default=True),
        el("cumulation", default=True),
        el("hierarchy", el("valuesOfPostableNodes", default=False, show=True),
           el("suppressNodes", default=False, suppress=False), el("name"), el("expandToLevel", default=True),
           el("positionOfChildNodes", default=False, up=False), el("sorting", default=True), active=False),
        el("sorting", default=True),
        xsi_type="Dimension", flatPosition=position, id=uid(iobj), drillStateExec="NodeCollapsed", infoObjectName=iobj)


def amount_member() -> str:
    return el(
        "members", hint(AMOUNT, "Value"), el("description", default=False, value="Net value"),
        el("calculation", el("applyToResult", "false"), el("cumulation", "false"), default=False,
           singleValuesAs="blank", resultAs="blank"),
        el("emphasize", default=False, emphasize=False), el("nodeExpanded", "false"),
        el("signInversion", default=False, invert=False), el("hidden", type="showAlways", default=False),
        el("scaling", default=True), el("decimals", default=True), el("currencyConversion", default=True),
        el("unitConversion", default=True),
        el("groups", el("tokens", el("fromValue", el("value", AMOUNT), el("type", "Value")), xsi_type="SelectionRange",
                        selectionType="keyFigure", operator="Equal", exclude=False, usageType="asFilter"),
           xsi_type="SelectionGroup", infoObject="1KYFNM", description="1KYFNM", constantSelection=False),
        xsi_type="MemberSelection", constSelection=False, id=uid("member"), flatPosition=1, drillStateExec="EndNode")


def query_xml() -> str:
    selections = [el("selections", hint(c, "InfoObject"), xsi_type="StandardFilterSelection", dimension=uid(c),
                     flatPosition=n, infoObject=c, usageType="asStartValue")
                  for n, c in enumerate(["1KYFNM", *ROWS])]
    main = el(
        "mainComponent", el("description", default=False, value="erpl-adt demo sales"), el("defaultHint"),
        el("runtimeProperties", forceCacheUsage=False, useSelectionOfStructureElements=False, readChildMembers=False,
           forceDBPushDown=0, calculateWithHighPrecision=False, noParallelProcessing=False, hanaOptimizations=0,
           materializeIntermediateQueryResultEnumField=0),
        el("supportFormulaMode", "false"), el("zeroPresentation", kind="withCurrency", customValue=""),
        el("planning", inputMode=False, symmetrical=False, newLines=False, readPosted=False),
        el("zeroSuppression", rows=False, columns=False), el("resultPosition", onTop=False, onLeft=False),
        el("keyDate", default=True), el("uniDispHierRows", active=False, level="00"),
        el("uniDispHierCols", active=False, level="00"),
        el("documentLinks", infoProvider=False, masterData=False, metaData=False),
        el("filter", *selections, id=uid("filter"), reusable=False),
        *(characteristic(c, 50 + n) for n, c in enumerate(ROWS)),
        el("columns", hint("1KYFNM", "InfoObject"), el("description", default=True, value="Key Figures"),
           el("visibility", "Standard"), amount_member(), xsi_type="CustomDimension", infoObjectName="1KYFNM",
           flatPosition=0, reusable=False, id=uid("1KYFNM"), drillStateExec="NodeCollapsed", suppressZeros=True,
           providerName=HCPR),
        xsi_type="Query", id=uid("query"), modified=False, sheetId=uid("sheet"), technicalName=QUERY,
        componentVersion="101", authoringTool="C", providerName=HCPR, reusable=True, genUniID=uid("gen"),
        rfcEnabled=False, easyQuery=False, odataSupport=False, hanaView=False, adjustFormatting=True,
        signPresentation="inFrontOf", drillStateExec="NodeCollapsed", suppressRepeatedKeyValues=True,
        showScalingFactor=False, firstCustomDimension=uid("1KYFNM"))
    ns = {"Qry": "http://www.sap.com/bw/Query.ecore", "xsi": "http://www.w3.org/2001/XMLSchema-instance",
          "bwCore": "http://www.sap.com/bw/modeling/BwCore.ecore", "adtCore": "http://www.sap.com/adt/core"}
    return ('<?xml version="1.0" encoding="utf-8"?><Qry:queryResource '
            + " ".join(f'xmlns:{k}="{v}"' for k, v in ns.items())
            + f">{el('schemaVersion', '1.0')}{main}</Qry:queryResource>")


def plain(text: str) -> str:
    return re.sub(r"\s+", " ", re.sub("<[^>]*>", " ", text)).strip()[:600]


class Bw:
    """One HTTP session on /sap/bw/modeling: the lock a save leaves is released by the same session."""

    def __init__(self, cfg: dict[str, str]):
        self.root = f"http://{cfg['host']}:{cfg['port']}"
        self.client = cfg["client"]
        login = base64.b64encode(f"{cfg['user']}:{cfg['password']}".encode()).decode()
        self.auth = {"Authorization": "Basic " + login, "sap-client": cfg["client"], "sap-language": "EN"}
        self.opener = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))
        self.token = None

    def call(self, method: str, path: str, body: str | None = None) -> tuple[int, str]:
        if method != "GET" and self.token is None:
            self.token = self._open("GET", "/discovery", None, {"X-CSRF-Token": "Fetch"})[2].get("x-csrf-token", "")
        code, text, _ = self._open(method, path, body, {"X-CSRF-Token": self.token or ""})
        return code, text

    def _open(self, method, path, body, extra):
        media = {"Accept": QUERY_MIME, "Content-Type": QUERY_MIME} if path.startswith("/query/") else {}
        request = urllib.request.Request(self.root + "/sap/bw/modeling" + path, method=method,
                                         headers={**self.auth, **media, **extra},
                                         data=body.encode() if body is not None else None)
        try:
            with self.opener.open(request, timeout=290) as r:
                return r.status, r.read().decode("utf-8", "replace"), r.headers
        except urllib.error.HTTPError as x:
            if x.code == 401:
                sys.exit("SAP refused the logon (401); not trying again")
            return x.code, x.read().decode("utf-8", "replace"), x.headers

    def query_exists(self) -> bool:
        return self.call("GET", f"/query/{QUERY}/a")[0] == 200

    def save_query(self) -> bool:
        if self.query_exists():
            print(f"FLOW OK QUERY {QUERY} exists")
            return True
        compuid = uid("query")
        code, text = self.call("POST", f"/query/{QUERY}/m?compuid={compuid}", query_xml())
        self.call("POST", f"/query/{QUERY}/a?action=unlock&compuid={compuid}", "")
        ok = code == 200 and self.query_exists()
        messages = re.findall(r"<atom:title>([^<]*)", text) or [plain(text)]
        print(f"FLOW OK QUERY {QUERY} saved" if ok else f"FLOW FAILED QUERY HTTP {code}: {' / '.join(messages)}")
        return ok

    def delete_query(self) -> bool:
        if not self.query_exists():
            return True
        code, text = self.call("GET", f"/query/{QUERY}/a")
        if f'providerName="{HCPR}"' not in text:
            print(f"FLOW FAILED QUERY {QUERY} is not on {HCPR}: not ours, not deleted")
            return False
        compuid = uid("query")
        code, text = self.call("POST", f"/query/{QUERY}/a?action=lock&compuid={compuid}", "")
        handle = re.search(r"<LOCK_HANDLE>([^<]+)", text)
        if not handle:
            print(f"FLOW FAILED QUERY not locked, HTTP {code}: {plain(text)}")
            return False
        code, text = self.call("DELETE", f"/query/{QUERY}/a?lockHandle={handle[1]}&compuid={compuid}")
        print(f"FLOW OK QUERY {QUERY} deleted" if code < 300 else f"FLOW FAILED QUERY HTTP {code}: {plain(text)}")
        return code < 300

    def logoff(self) -> None:
        try:
            self.opener.open(f"{self.root}/sap/public/bc/icf/logoff?sap-client={self.client}", timeout=30).close()
        except OSError:
            pass


def main(action: str) -> int:
    cfg = settings()
    cli, bw = Cli(cfg), Bw(cfg)
    try:
        if action == "create":
            ok = run_abap(cli, "CREATE") and bw.save_query()
        elif action == "cleanup":
            ok = bw.delete_query() and run_abap(cli, "DROP")
        else:
            found = cli.run("bw", "xref", "AREA", AREA, "--json", check=False)
            print(found.stdout or found.stderr)
            ok = found.returncode == 0
    finally:
        bw.logoff()
    return 0 if ok else 3


if __name__ == "__main__":
    if len(sys.argv) != 2 or sys.argv[1] not in ("create", "cleanup", "status"):
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1]))
