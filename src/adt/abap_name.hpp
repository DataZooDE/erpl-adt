#pragma once

// The one pattern for a repository object name in ABAP or CDS source, as a
// fragment for std::regex. Names may live in a namespace (/BI0/OICALDAY), and
// a pattern of one's own that forgets it drops such objects without a trace
// (GitHub #133). scripts/check_adt_patterns.py enforces its use.
// adt-pattern-ok: the shared pattern itself
#define ERPL_ABAP_NAME R"((?:/[A-Za-z0-9_]+/)?[A-Za-z_]\w*)"
