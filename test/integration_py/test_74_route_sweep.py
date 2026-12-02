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
import subprocess

import pytest

pytestmark = pytest.mark.errors

ADT = "/sap/bc/adt"

# Exit codes a command may end with because a route is missing. Not 99 (internal
# error or a validation that never asked SAP), and never a signal.
HONEST_FAILURES = (1, 2, 5, 8, 9)
RANDOM = f"{ADT}/oo/classes/cl_abap_random"

# (route to hide, command, key of the answer that must not shrink, or a function of
# stdout; None: all of it)
READS = [
    ("/ddic/tables", ("ddic", "table", "SFLIGHT"), "fields"),
    ("/ddic/tables", ("ddic", "table", "BUT000", "--raw"),
     # The structures route describes the same table in slightly different XML.
     lambda xml: ('adtcore:name="BUT000"' in xml, "blueSource" in xml)),
    ("/ddic/structures", ("ddic", "table", "BAPIRET2"), "fields"),
    ("/ddic/ddl/sources", ("ddic", "cds", "I_LANGUAGE"), "source"),
    ("/packages", ("package", "exists", "SABAPDEMOS"), "exists"),
    ("/oo/classes", ("object", "read", RANDOM), None),
    ("/oo/classes", ("source", "read", f"{RANDOM}/source/main"), None),
    ("/oo/classes", ("source", "check", f"{RANDOM}/source/main"), None),
    ("/oo/classes", ("test", "run", RANDOM), None),
    ("/oo/classes", ("test", "run", f"{RANDOM}/source/main"), None),
    ("/oo/classes", ("check", "run", f"{RANDOM}/source/main"), "findings"),  # the worklist id is new each time
    ("/abapunit", ("test", "run", RANDOM), None),
    ("/atc", ("check", "run", RANDOM), None),
    ("/checkruns", ("source", "check", f"{RANDOM}/source/main"), None),
    ("/runtime/dumps", ("dump", "list"), None),
    ("/repository/informationsystem", ("search", "query", "CL_ABAP_RANDOM"), None),
    ("/repository/nodestructure", ("package", "list", "SABAPDEMOS"), None),
]

UNCERTAIN = ("does not offer", "does not say whether", "could confirm it failed",
             "could not be verified", "could not be read")


def verdict(direct, hidden, key):
    """Why the answer without the route is wrong, or None. Both are finished processes."""
    if hidden.returncode == 0:
        want, got = direct.stdout, hidden.stdout
        if callable(key):
            want, got = key(want), key(got)
        elif key:
            want, got = json.loads(want)[key], json.loads(got or "{}").get(key)
        return None if got == want else "exit 0 with another answer than with the route"
    if hidden.returncode not in HONEST_FAILURES:
        return f"exit {hidden.returncode} is no answer to a missing route"
    text = (hidden.stdout + hidden.stderr).lower()
    if not hidden.stderr.strip():
        return "failed without a word"
    if not any(doubt in text for doubt in UNCERTAIN):
        return "does not say that the service may be missing"
    return None


@pytest.mark.parametrize("body", ["sap", "plain"])
@pytest.mark.parametrize("route,command,key", READS,
                         ids=[f"{r.strip('/')}-{'-'.join(c[:2])}-{i}"
                              for i, (r, c, _) in enumerate(READS)])
def test_existing_object_is_not_denied(cli, cli_without_routes, route, command, key, body):
    direct = cli.run(*command)
    assert direct.returncode == 0, f"broken without the proxy: {direct.stderr}"
    with cli_without_routes(ADT + route, body=body) as runner:
        hidden = runner.run(*command)
    problem = verdict(direct, hidden, key)
    assert problem is None, f"{problem}\n{hidden.stdout[:300]}\n{hidden.stderr[:600]}"


@pytest.mark.parametrize("planted,caught", [
    ((0, '{"a":1}', ""), False),
    ((0, "{}", ""), True),
    ((0, "", ""), True),
    ((2, "", "This system does not offer the ADT resource /x"), False),
    ((2, "", "Class X does not exist"), True),
    ((2, "", ""), True),
    ((99, "", "does not offer"), True),
    ((-11, "", ""), True),
])
def test_the_sweep_itself(planted, caught):
    """Offline: the assertion above must catch each false answer."""
    direct = subprocess.CompletedProcess([], 0, '{"a":1}', "")
    assert (verdict(direct, subprocess.CompletedProcess([], *planted), "a") is not None) == caught
    if planted[1] != "{}":
        assert (verdict(direct, subprocess.CompletedProcess([], *planted), None) is not None) == caught
