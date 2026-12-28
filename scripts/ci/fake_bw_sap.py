"""A stand-in BW system for CI: answers GETs from test/testdata/bw, 404 otherwise.

Only what `catalog sync --infoarea` reads, and the data preview of a few tables. No SAP system is
involved.
"""

import re
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from xml.sax.saxutils import escape

FIXTURES = Path(__file__).resolve().parents[2] / "test" / "testdata" / "bw"
INFOAREA = "ZFIXTURES"

# (type, name, fixture) listed in the InfoArea.
OBJECTS = (
    ("IOBJ", "0D_FC_PRICE", "live_iobj_0D_FC_PRICE.xml"),
    ("IOBJ", "0D_FC_N_STK", "live_iobj_0D_FC_N_STK.xml"),
    ("IOBJ", "0D_FC_CUST", "live_iobj_0D_FC_CUST.xml"),
    ("ADSO", "ZT133E1", "live_adso_ZT133E1.xml"),
    ("HCPR", "ZSDC01", "live_hcpr_ZSDC01.xml"),
    ("TRFN", "ZTRFN_COMPLEX", "bw_object_trfn_complex.xml"),
)

# One data flow from a DataSource to queries, every name of it made up:
# RSDS ZRSDS_ERP -> TRFN ZTRFN_COMPLEX (and DTP ZDTP_ERP_SALES) -> ADSO ZSDR01
# -> HCPR ZSDC01 -> queries. ZT133E1 has a query of its own.
SOURCE_SYSTEM = "ERPCLNT100"
RSDS = "ZRSDS_ERP"
DTP = "ZDTP_ERP_SALES"

_WAERS = b'''<field name="WAERS">
      <inlineType name="CHAR" length="5"/>
      <description label="Currency"/>
      <fieldProperties position="0004" transfer="true"/>
    </field>
    <keyField>'''

# name -> (fixture it is adapted from, {old: new}). InfoObjects the fixtures do
# not describe are swapped for ones they do.
ADAPTED = {
    RSDS: ("bw_object_rsds.xml", {
        b"ZSRC_SALES": RSDS.encode(), b"ECLCLNT100": SOURCE_SYSTEM.encode(),
        b"Sales DataSource": b"ERP Source", b"$BIC$ZPLANT": b"WERKS",
        b"QUANTITY": b"AMOUNT", b"<keyField>#///0001/MATNR": _WAERS + b"#///0001/MATNR",
    }),
    DTP: ("bw_object_dtp.xml", {
        b"ZDTP_SALES": DTP.encode(), b"ZSRC_SALES": RSDS.encode(),
        b"ECLCLNT100": SOURCE_SYSTEM.encode(), b"ZSALES_DATA": b"ZSDR01",
        b"Sales Data Transfer": b"Load sales from ERP",
    }),
    "ZTRFN_COMPLEX": ("bw_object_trfn_complex.xml", {
        b"ZADSO_STAGE": b"ZSDR01", b"Stage ADSO": b"Sales orders",
    }),
    "ZQ_SALES_OVERVIEW": ("live_query_0D_FC_NW_C01_Q0007.xml", {
        b"Monthly Sales by Product Group (Dyn. Date)": b"Sales overview",
        b"0D_FC_NW_C01_Q0007": b"ZQ_SALES_OVERVIEW", b'"0D_NW_C01"': b'"ZSDC01"',
        b"0D_NW_PROD__0D_NW_PRDCT": b"0D_FC_CUST__0D_FC_DAREA",
        b"0D_NW_PROD__0D_NW_PRDGP": b"0D_FC_CUST__0D_FC_DREG",
        b"0D_NW_PROD": b"0D_FC_CUST", b"0D_NW_SORG": b"0D_FC_DREG",
        b"0D_NW_VERS": b"0D_FC_DAREA",
    }),
    "ZQ_SALES_BY_CUSTOMER": ("live_query_0D_FC_AE_CONDITION_Q0002.xml", {
        b'adtCore:description=""': b'adtCore:description="Sales by customer"',
        b"0D_FC_AE_CONDITION_Q0002": b"ZQ_SALES_BY_CUSTOMER", b"0D_FC_C01": b"ZSDC01",
        b"0d_fc_c01": b"zsdc01", b"0D_FC_PH2": b"0D_FC_DREG",
    }),
    "ZQ_STOCK_BY_PERIOD": ("live_query_0D_FC_AE_CURNTMEM_Q001.xml", {
        b'adtCore:description="0D_FC_AE_CURNTMEM_Q001"': b'adtCore:description="Stock by period"',
        b"0D_FC_AE_CURNTMEM_Q001": b"ZQ_STOCK_BY_PERIOD", b"0D_FC_C01": b"ZT133E1",
        b"0d_fc_c01": b"zt133e1",
    }),
}

QUERIES = {
    "ZQ_SALES_OVERVIEW": "Sales overview",
    "ZQ_SALES_BY_CUSTOMER": "Sales by customer",
    "ZQ_STOCK_BY_PERIOD": "Stock by period",
}
# A query SAP lists in the InfoArea; the others are only known as users of their
# provider (is/xref).
LISTED_QUERY = "ZQ_SALES_BY_CUSTOMER"
USERS = {("HCPR", "ZSDC01"): ("ZQ_SALES_OVERVIEW",),
         ("ADSO", "ZT133E1"): ("ZQ_STOCK_BY_PERIOD",)}


def adapted(name: str) -> bytes:
    fixture, replacements = ADAPTED[name]
    body = (FIXTURES / fixture).read_bytes()
    for old, new in replacements.items():
        assert old in body, f"{fixture} no longer holds {old!r}"
        body = body.replace(old, new)
    return body


def _xref(names) -> bytes:
    entries = "".join(
        f'<entry><title>{QUERIES[name]}</title><id>/sap/bw/modeling/query/{name}/a</id>'
        '<content type="application/xml">'
        f'<bwModel:xrefResult objectName="{name}" objectType="ELEM" objectVersion="A" '
        f'objectStatus="ACT" objectDesc="{QUERIES[name]}"/></content></entry>'
        for name in names
    )
    return (
        '<feed xmlns="http://www.w3.org/2005/Atom" '
        f'xmlns:bwModel="http://www.sap.com/bw/modeling">{entries}</feed>'
    ).encode()


def _listing(objects) -> bytes:
    def uri(kind, name):
        if kind == "RSDS":  # the source system is part of a DataSource's address
            return f"/sap/bw/modeling/rsds/{name.lower()}/{SOURCE_SYSTEM}/a"
        return f"/sap/bw/x/{name}/a"

    entries = "".join(
        '<atom:entry><atom:content type="application/xml">'
        f'<bwModel:object objectName="{name}" objectType="{kind}" objectVersion="A" '
        'objectStatus="ACT"'
        + (f' objectDesc="{QUERIES[name]}"' if name in QUERIES else "")
        + "/></atom:content>"
        f"<atom:id>{uri(kind, name)}</atom:id>"
        f"<atom:title>{QUERIES.get(name, name)}</atom:title></atom:entry>"
        for kind, name in objects
    )
    return (
        '<atom:feed xmlns:atom="http://www.w3.org/2005/Atom" '
        f'xmlns:bwModel="http://www.sap.com/bw/modeling">{entries}</atom:feed>'
    ).encode()


def _routes():
    listed = [(kind, name) for kind, name, _ in OBJECTS]
    listed += [("RSDS", RSDS), ("DTPA", DTP), ("ELEM", LISTED_QUERY)]
    routes = [("infoproviderstructure/area/" + INFOAREA.lower(), _listing(listed))]
    for kind, name, fixture in OBJECTS:
        body = adapted(name) if name in ADAPTED else (FIXTURES / fixture).read_bytes()
        routes.append((f"/modeling/{kind.lower()}/{name.lower()}/", body))
    routes.append((f"/modeling/rsds/{RSDS.lower()}/{SOURCE_SYSTEM.lower()}/", adapted(RSDS)))
    routes.append((f"/modeling/dtpa/{DTP.lower()}/", adapted(DTP)))
    for name in QUERIES:
        routes.append((f"/modeling/query/{name.lower()}/", adapted(name)))
    for path in FIXTURES.glob("live_iobj_*.xml"):
        name = path.stem[len("live_iobj_"):].lower()
        routes.append((f"/modeling/iobj/{name}/", path.read_bytes()))
    # The transformation that loads the DTP's target, for the DTP's lineage.
    routes.append(("is/xref?objecttype=adso&objectname=zsdr01&associatedobjecttype=trfn",
                   _listing([("TRFN", "ZTRFN_COMPLEX")])))
    for (kind, name), users in USERS.items():
        routes.append((f"is/xref?objecttype={kind.lower()}&objectname={name.lower()}", _xref(users)))
    routes.append(("is/xref", _listing(())))
    return routes


# The data preview (/sap/bc/adt/datapreview/freestyle): table -> (columns, rows). A column is
# (name, type, description, is key). ZSECRET is refused, everything else is unknown.
PREVIEW = {
    "T000": ((("MANDT", "C", "Client", True), ("MTEXT", "C", "Name", False)),
             (("000", "SAP SE"), ("001", "Fixture client"))),
    "/BIC/AZT133E12": ((("ZCUSTOMER", "C", "Customer", True), ("AMOUNT", "P", "Amount", False)),
                       tuple((f"C{i:04d}", f"{i * 10}.50") for i in range(1, 151))),
    "/BI0/PD_FC_CUST": ((("D_FC_CUST", "C", "Customer", True), ("OBJVERS", "C", "Version", True)),
                        (("4711", "A"),)),
}


def _table(names, *rows):
    return tuple((name, "C", name, False) for name in names.split()), rows


# The process chain ZSALES_DAILY: start -> the DTP -> activation of its target. The WHERE of a
# statement is not looked at.
PREVIEW.update({
    "RSPCCHAIN": _table(
        "CHAIN_ID OBJVERS TYPE VARIANTE LNR EVENT_START EVENTP_START EVENT_GREEN EVENTP_GREEN",
        ("ZSALES_DAILY", "A", "TRIGGER", "ZSTART", "1", "", "", "RSPROCESS", "E1"),
        ("ZSALES_DAILY", "A", "DTP_LOAD", DTP, "1", "RSPROCESS", "E1", "RSPROCESS", "E2"),
        ("ZSALES_DAILY", "A", "ADSOACT", "ZACT_SALES", "1", "RSPROCESS", "E2", "", "")),
    "RSPCCHAINT": _table("LANGU CHAIN_ID OBJVERS TXTLG",
                         ("E", "ZSALES_DAILY", "A", "Daily sales load")),
    "RSPCCHAINATTR": _table("CHAIN_ID OBJVERS OBJSTAT TSTPNM TIMESTMP",
                            ("ZSALES_DAILY", "A", "ACT", "DEVELOPER", "20261201080000")),
    "RSPCTRIGGER": _table("VARIANTE OBJVERS STARTDTTYP SDLSTRTDT SDLSTRTTM PERIODIC PRDDAYS",
                          ("ZSTART", "A", "D", "20261201", "040000", "X", "001")),
    "RSPCVARIANT": _table("TYPE VARIANTE OBJVERS LNR FNAM SIGN OPT LOW HIGH",
                          ("ADSOACT", "ZACT_SALES", "A", "1", "DTA_ADSO", "I", "EQ", "ZSDR01", "")),
    "RSBKDTP": _table("DTP OBJVERS SRC SRCTLOGO TGT TGTTLOGO",
                      (DTP, "A", RSDS, "RSDS", "ZSDR01", "ADSO")),
})


def _preview_xml(columns, rows) -> bytes:
    parts = ['<?xml version="1.0" encoding="utf-8"?>',
             '<dataPreview:tableData xmlns:dataPreview="http://www.sap.com/adt/dataPreview">']
    for index, (name, kind, description, key) in enumerate(columns):
        cells = "".join(f"<dataPreview:data>{escape(row[index])}</dataPreview:data>" for row in rows)
        parts.append(
            "<dataPreview:columns>"
            f'<dataPreview:metadata dataPreview:name="{name}" dataPreview:type="{kind}" '
            f'dataPreview:description="{description}" dataPreview:keyAttribute="{str(key).lower()}"/>'
            f"<dataPreview:dataSet>{cells}</dataPreview:dataSet></dataPreview:columns>")
    parts.append("</dataPreview:tableData>")
    return "".join(parts).encode()


def _preview(path: str, statement: str) -> tuple[int, bytes]:
    table = re.search(r"FROM\s+(\S+)", statement)
    name = table.group(1) if table else ""
    message = {"ZSECRET": (403, "No authorization to read ZSECRET")}.get(name)
    if name not in PREVIEW:
        status, text = message or (400, f"{name} is unknown")
        # An unknown table is told apart by its message number, as SAP sends it.
        keys = ('<properties><entry key="T100KEY-ID">ADT_DATAPREVIEW_MSG</entry>'
                '<entry key="T100KEY-NO">022</entry></properties>' if status == 400 else "")
        return status, (f'<exc:exception xmlns:exc="http://www.sap.com/abapxml/types/communicationframework">'
                        f"<message>{escape(text)}</message>{keys}</exc:exception>").encode()
    columns, rows = PREVIEW[name]
    limit = int(re.search(r"rownumber=(\d+)", path, re.I).group(1))
    return 200, _preview_xml(columns, rows[:limit])


def serve(overrides: dict[str, bytes | None] | None = None) -> ThreadingHTTPServer:
    """Start on a free loopback port in the background; call shutdown() when done.

    `overrides` maps a route path fragment (e.g. "/modeling/iobj/0currency/") to
    the body served for it instead; None answers 404.
    """
    routes = list((overrides or {}).items()) + _routes()

    class Handler(BaseHTTPRequestHandler):
        def do_POST(self):
            length = int(self.headers.get("Content-Length") or 0)
            statement = self.rfile.read(length).decode()
            if "/datapreview/freestyle" in self.path.lower():
                self._answer(*_preview(self.path, statement))
            else:
                self._answer(404, b"")

        def _answer(self, status, body):
            self.send_response(status)
            self.send_header("Content-Type", "application/xml")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            path = self.path.lower()
            body = next((b for part, b in routes if part in path), None)
            csrf = self.headers.get("x-csrf-token", "").lower() == "fetch"
            if csrf:
                body = b""
            self.send_response(200 if body is not None else 404)
            if csrf:
                self.send_header("x-csrf-token", "fake-token")
            self.send_header("Content-Type", "application/xml")
            self.send_header("Content-Length", str(len(body or b"")))
            self.end_headers()
            self.wfile.write(body or b"")

        def log_message(self, *args):
            pass

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server
