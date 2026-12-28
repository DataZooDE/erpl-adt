"""What the catalog reads from the BW tables is what the tables hold.

Transformations, DTPs and process chains of a BW without their BW Modeling
resources. Reads only. Needs an InfoArea with a loaded flow and its process
chains; set BW_CHAIN_INFOAREA to name another one than ZPN.
"""

import json
import os

import duckdb
import pytest

pytestmark = [pytest.mark.bw, pytest.mark.live, pytest.mark.timeout(1000)]

AREA = os.environ.get("BW_CHAIN_INFOAREA", "ZPN")

# The columns erpl-adt reads by name. Few systems have rows in all of these
# tables, but every one refuses a column that does not exist.
COLUMNS = {
    "RSPCCHAIN": "CHAIN_ID OBJVERS TYPE VARIANTE LNR EVENT_START EVENTP_START EVENT_GREEN "
                 "EVENTP_GREEN EVENT_RED EVENTP_RED GREEN_EQ_RED",
    "RSPCCHAINT": "CHAIN_ID OBJVERS LANGU TXTLG",
    "RSPCCHAINATTR": "CHAIN_ID OBJVERS TSTPNM TIMESTMP CREATED",
    "RSPCTRIGGER": "VARIANTE OBJVERS STARTDTTYP EVENTID META PERIODIC SDLSTRTDT SDLSTRTTM "
                   "PRDMINS PRDHOURS PRDDAYS PRDWEEKS PRDMONTHS",
    "RSPCVARIANT": "TYPE VARIANTE OBJVERS LNR FNAM SIGN OPT LOW HIGH",
    "RSBKDTP": "DTP OBJVERS SRC SRCTLOGO TGT TGTTLOGO",
    "RSTRAN": "TRANID OBJVERS GLBCODE GLBCODE2 STARTROUTINE ENDROUTINE EXPERT TRANPROG",
    "RSTRANFIELD": "TRANID OBJVERS RULEID STEPID PARAMTYPE FIELDNM RULEPOSIT",
    "RSTRANSTEPODSO": "TRANID OBJVERS RULEID STEPID ODSOBJECT",
    "RSTRANSTEPADSO": "TRANID OBJVERS RULEID STEPID ADSONM",
    "RSTRANSTEPUNIT": "TRANID OBJVERS RULEID STEPID CONV_TLOGO CONVERSION",
    "RSTRANSTEPIOBJ": "TRANID OBJVERS RULEID STEPID",
    "RSTRANSTEPSCRIPT": "TRANID OBJVERS RULEID STEPID CODEID SCRIPT",
    "RSAABAP": "CODEID OBJVERS LINE_NO LINE",
    "RSFOBUEV001": "FORMID OBJVERS LINE FSYM",
}


def sync(cli, db):
    result = cli.run("catalog", "sync", db, "--sid", "A4H", "--infoarea", AREA,
                     "--with-routine-source", timeout=900)
    assert result.returncode == 0, result.stderr
    return json.loads(result.stdout)


def rows_of(cli, table, *where):
    args = [arg for condition in where for arg in ("--where", condition)]
    result = cli.run("data", "preview", table, "--type", "table", "--rows", "1000", *args)
    assert result.returncode == 0, result.stderr
    data = json.loads(result.stdout)
    assert len(data["rows"]) < 1000, f"{table}: too many rows to compare with"
    names = [column["name"] for column in data["columns"]]
    return [dict(zip(names, row)) for row in data["rows"]]


@pytest.fixture(scope="module")
def area(cli, tmp_path_factory):
    db = str(tmp_path_factory.mktemp("tables") / "area.duckdb")
    first = sync(cli, db)
    with duckdb.connect(db, read_only=True) as con:
        def names(object_type):
            return {name for (name,) in con.execute(
                "SELECT technical_name FROM entities WHERE object_type = ? "
                "AND package_or_infoarea IS NOT NULL", [object_type]).fetchall()}
        return {"db": db, "first": first, "chains": names("RSPC"), "dtps": names("DTPA")}


@pytest.mark.parametrize("table", COLUMNS)
def test_the_columns_read_exist(cli, table):
    result = cli.run("data", "preview", table, "--type", "table", "--rows", "1",
                     "--columns", COLUMNS[table].replace(" ", ","))
    assert result.returncode == 0, result.stderr


def test_everything_was_read(area):
    assert area["first"]["status"] == "ok", area["first"]["warnings"]


def test_every_chain_that_loads_the_area_is_there(cli, area):
    loads = rows_of(cli, "RSPCCHAIN", "TYPE=DTP_LOAD", "OBJVERS=A")
    want = {row["CHAIN_ID"] for row in loads if row["VARIANTE"] in area["dtps"]}
    if not want:
        pytest.skip(f"no process chain loads InfoArea {AREA}")
    assert want <= area["chains"]


def test_the_steps_of_a_chain_are_those_of_the_table(cli, area):
    with duckdb.connect(area["db"], read_only=True) as con:
        for chain in sorted(area["chains"]):
            rows = rows_of(cli, "RSPCCHAIN", f"CHAIN_ID={chain}", "OBJVERS=A")
            want = sorted((r["TYPE"], r["VARIANTE"], int(r["LNR"])) for r in rows)
            steps = con.execute(
                "SELECT s.step_type, s.variant, s.number FROM bw_chain_steps s JOIN entities e "
                "ON e.id = s.entity_id WHERE e.technical_name = ?", [chain]).fetchall()
            assert sorted(steps) == want, chain


def test_a_second_sync_finds_nothing_changed(cli, area):
    again = sync(cli, area["db"])
    assert (again["added"], again["changed"], again["removed"]) == (0, 0, 0), again
