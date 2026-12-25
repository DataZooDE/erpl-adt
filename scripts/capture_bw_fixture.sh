#!/usr/bin/env bash
# Capture one BW object document from a local A4H as a test fixture. Read only.
#
#   scripts/capture_bw_fixture.sh <type> <name> [version]
#   scripts/capture_bw_fixture.sh hcpr ZSDC01
#   scripts/capture_bw_fixture.sh rsds ZSOURCE/A4HCLNT001     # name/source-system
#
# Credentials come from the JSON file named by ERPL_ADT_CREDS, else
# ./.adt.creds (as written by 'erpl-adt login'). The password is handed to curl
# in a private config file, never on a command line or on the terminal.
# Writes test/testdata/bw/live_<type>_<name>.xml.
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "Usage: $0 <type> <name> [version]" >&2
    exit 99
fi

type=$(printf '%s' "$1" | tr '[:upper:]' '[:lower:]')
name=$2
version=${3:-a}
creds=${ERPL_ADT_CREDS:-./.adt.creds}
repo=$(cd "$(dirname "$0")/.." && pwd)

if [[ ! $type =~ ^[a-z]+$ || ! $version =~ ^[amd]$ || ! $name =~ ^[A-Za-z0-9_/]+$ ]]; then
    echo "Invalid type, name or version" >&2
    exit 99
fi
if [[ ! -r $creds ]]; then
    echo "No credentials file: $creds (set ERPL_ADT_CREDS)" >&2
    exit 1
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
umask 077

# Writes the curl config; prints the base URL and the client.
connection=$(python3 -I - "$creds" "$tmp/curl.cfg" <<'PY'
import json, sys

creds = json.load(open(sys.argv[1]))
def quoted(value):
    return value.replace("\\", "\\\\").replace('"', '\\"')
with open(sys.argv[2], "w") as config:
    config.write('user = "%s:%s"\n' % (quoted(creds["user"]), quoted(creds["password"])))
scheme = "https" if creds.get("use_https") else "http"
print("%s://%s:%s %s" % (scheme, creds.get("host", "localhost"),
                        creds.get("port", 50000), creds.get("client", "001")))
PY
)
base=${connection% *}
client=${connection#* }

# A4H can take a minute to answer.
request() {
    curl --silent --show-error --max-time 180 --config "$tmp/curl.cfg" "$@"
}

# The newest media type discovery announces for the type, else the default.
request --output "$tmp/discovery.xml" \
    --header 'Accept: application/atomsvc+xml' \
    "$base/sap/bw/modeling/discovery?sap-client=$client" || true

accept=$(python3 -I - "$tmp/discovery.xml" "$type" <<'PY'
import re, sys
import xml.etree.ElementTree as ET

term = sys.argv[2]
found = []
try:
    for collection in ET.parse(sys.argv[1]).iter():
        if not collection.tag.endswith("}collection"):
            continue
        terms = [c.get("term") for c in collection if c.tag.endswith("}category")]
        if term not in terms:
            continue
        for accept in collection:
            text = (accept.text or "").strip()
            version = re.search(r"-v(\d+)_(\d+)_(\d+)", text)
            if accept.tag.endswith("}accept") and version:
                found.append((tuple(map(int, version.groups())), text))
except (OSError, ET.ParseError):
    pass

# Keep in step with src/adt/bw_media_types.cpp.
defaults = {
    "iobj": "application/vnd.sap-bw-modeling.iobj-v2_3_0+xml",
    "adso": "application/vnd.sap.bw.modeling.adso-v1_2_0+xml",
    "hcpr": "application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml",
    "infoprov": "application/vnd.sap.bw.modeling.iprov-v1_13_0+xml",
    "trfn": "application/vnd.sap.bw.modeling.trfn-v1_0_0+xml",
    "dtpa": "application/vnd.sap.bw.modeling.dtpa-v1_0_0+xml",
    "rsds": "application/vnd.sap.bw.modeling.rsds+xml",
    "query": "application/vnd.sap.bw.modeling.query-v1_10_0+xml",
    "variable": "application/vnd.sap.bw.modeling.variable-v1_9_0+xml",
    "rkf": "application/vnd.sap.bw.modeling.rkf-v1_9_0+xml",
    "ckf": "application/vnd.sap.bw.modeling.ckf-v1_9_0+xml",
    "filter": "application/vnd.sap.bw.modeling.filter-v1_8_0+xml",
    "structure": "application/vnd.sap.bw.modeling.structure-v1_8_0+xml",
}
print(max(found)[1] if found else defaults.get(term, "application/xml"))
PY
)

lower=$(printf '%s' "$name" | tr '[:upper:]' '[:lower:]')
path=""
IFS=/ read -r -a parts <<<"$lower"
for part in "${parts[@]}"; do
    # A leading slash of a namespace name is not supported here.
    [[ -n $part ]] || { echo "Empty name segment in: $name" >&2; exit 99; }
    path+="/$part"
done

status=$(request --output "$tmp/object.xml" --write-out '%{http_code}' \
    --header "Accept: $accept" \
    "$base/sap/bw/modeling/$type$path/$version?sap-client=$client")
if [[ $status != 200 ]]; then
    echo "HTTP $status for $type $name (Accept: $accept)" >&2
    exit 1
fi

target="$repo/test/testdata/bw/live_${type}_${name//\//_}.xml"
cp "$tmp/object.xml" "$target"
chmod 644 "$target"
echo "$target ($accept)"
