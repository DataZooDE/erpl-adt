"""Hide one ADT route at a time: no command may deny an object that exists.

Guard for the fault behind GitHub #35 and #133. Releases differ in the routes they
serve, and "no such route" was read as "no such object". Every command below works on
the live system; through the proxy its route answers 404. Then the command may only

* succeed with the same answer, through a fallback route, or
* fail and say that it cannot tell, or that this system lacks the service.

It must not exit 0 with less, and not claim that the object is missing. A new read
command belongs into READS.
"""

import json

import pytest

pytestmark = pytest.mark.errors

ADT = "/sap/bc/adt"

# (route to hide, command, key of the answer that must not shrink or None)
READS = [
    ("/ddic/tables", ("ddic", "table", "SFLIGHT"), "fields"),
    ("/ddic/tables", ("ddic", "table", "BUT000", "--raw"), None),
    ("/ddic/structures", ("ddic", "table", "BAPIRET2"), "fields"),
    ("/ddic/ddl/sources", ("ddic", "cds", "I_LANGUAGE"), "source"),
    ("/packages", ("package", "exists", "SABAPDEMOS"), "exists"),
    ("/oo/classes", ("object", "read", f"{ADT}/oo/classes/cl_abap_random"), None),
    ("/oo/classes", ("source", "read", f"{ADT}/oo/classes/cl_abap_random/source/main"), None),
    ("/oo/classes", ("source", "check", f"{ADT}/oo/classes/cl_abap_random/source/main"), None),
    ("/oo/classes", ("test", "run", f"{ADT}/oo/classes/cl_abap_random"), None),
    ("/abapunit", ("test", "run", f"{ADT}/oo/classes/cl_abap_random"), None),
    ("/atc", ("check", "run", f"{ADT}/oo/classes/cl_abap_random"), None),
    ("/checkruns", ("source", "check", f"{ADT}/oo/classes/cl_abap_random/source/main"), None),
    ("/runtime/dumps", ("dump", "list"), None),
    ("/repository/informationsystem", ("search", "query", "CL_ABAP_RANDOM"), None),
    ("/repository/nodestructure", ("package", "list", "SABAPDEMOS"), None),
]

DENIALS = ("does not exist", "not found")
UNCERTAIN = ("does not offer", "does not say whether", "could confirm it failed",
             "could not be verified")


@pytest.mark.parametrize("body", ["sap", "plain"])
@pytest.mark.parametrize("route,command,key", READS,
                         ids=[f"{r.strip('/')}-{'-'.join(c[:2])}" for r, c, _ in READS])
def test_existing_object_is_not_denied(cli, cli_without_routes, route, command, key, body):
    direct = cli.run(*command)
    assert direct.returncode == 0, f"broken without the proxy: {direct.stderr}"

    with cli_without_routes(ADT + route, body=body) as runner:
        result = runner.run(*command)

    if result.returncode == 0:
        assert bool(result.stdout.strip()) == bool(direct.stdout.strip())
        if key:
            assert json.loads(result.stdout)[key] == json.loads(direct.stdout)[key]
        elif command[0] in ("search", "package", "dump"):
            assert result.stdout == direct.stdout
        return
    text = (result.stdout + result.stderr).lower()
    if any(denial in text for denial in DENIALS):
        assert any(doubt in text for doubt in UNCERTAIN), result.stderr
