"""Reject accidental dynamic/system GSS bindings in a macOS MIT client."""
import argparse
import re
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument('binary')
args = parser.parse_args()
if sys.platform != 'darwin':
    parser.error('This linkage check requires native macOS tooling')
linked = subprocess.check_output(['otool', '-L', args.binary], text=True)
imports = subprocess.check_output(['nm', '-m', '-u', args.binary], text=True)
for line in linked.splitlines()[1:]:
    dependency = line.strip().split(" (", 1)[0]
    if not dependency.startswith(("/usr/lib/", "/System/Library/")):
        raise SystemExit('Non-system dynamic dependency: ' + dependency)
    if re.search(r'GSS\.framework|lib(?:gssapi|krb5|k5crypto|krb5support|com_err)', line):
        raise SystemExit('Unexpected dynamic Kerberos/GSS dependency: ' + line.strip())
if 'Kerberos.framework/' not in linked:
    raise SystemExit('Native credential-cache framework is not linked')
for line in imports.splitlines():
    if re.search(r'\b_(?:gss_|krb5_|krb5int_|profile_)', line):
        raise SystemExit('Unexpected dynamic Kerberos/GSS symbol: ' + line.strip())
print('Static MIT Kerberos linkage and native cache framework verified')
