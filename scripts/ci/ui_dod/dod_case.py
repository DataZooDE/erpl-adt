"""One DoD case: the tool calls a screen makes and the SQL it must agree with.

cases/<task>.py defines CASES = [Case(...)]. A string "$id:<technical_name>" in
arguments or parameters stands for that entity's id.
"""

from dataclasses import dataclass, field


# Edge kinds whose from -> to says where the data moves: there `to` depends on `from`.
DATA_FLOW = {"hcpr_input", "lineage", "field_mapping", "xref", "elem-provider"}


def dependency_edges(relation: str, out: list, into: list) -> list:
    """(edge, other end) of `depends-on` or `used-by`, from the raw catalog_edges (`out`) and
    catalog_where_used (`into`) edges. `uses` is a dependency only from a function module."""
    def flow(edge):
        return edge["kind"] in DATA_FLOW or (
            edge["kind"] == "uses" and edge.get("from_object_type") != "FUGR/FF")

    depends = relation == "depends-on"
    return ([(e, "to") for e in out if flow(e) != depends] +
            [(e, "from") for e in into if flow(e) == depends])


@dataclass(frozen=True)
class Case:
    name: str                       # -> <name>.payload.json, <name>.expected.json
    calls: list = field(default_factory=list)    # (tool, arguments)
    queries: list = field(default_factory=list)  # (query, params) or (key, query, params)
    ids: dict = field(default_factory=dict)      # key in expected -> technical_name
