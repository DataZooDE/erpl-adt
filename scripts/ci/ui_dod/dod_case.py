"""One DoD case: the tool calls a screen makes and the SQL it must agree with.

cases/<task>.py defines CASES = [Case(...)]. A string "$id:<technical_name>" in
arguments or parameters stands for that entity's id.
"""

from dataclasses import dataclass, field


@dataclass(frozen=True)
class Case:
    name: str                       # -> <name>.payload.json, <name>.expected.json
    calls: list = field(default_factory=list)    # (tool, arguments)
    queries: list = field(default_factory=list)  # (query, params) or (key, query, params)
    ids: dict = field(default_factory=dict)      # key in expected -> technical_name
