#!/usr/bin/env bash
# Builds the documentation site: the API reference with Doxygen into docs/api/ (see Doxyfile), then the pages with MkDocs into
# build/site/ (see mkdocs.yml). A Doxygen warning fails the build, and MkDocs runs in strict mode, so a broken link or a page
# missing from the navigation fails it too. So does a copy of an example in README.md that differs from the file. To preview
# the site, see "Documentation" in CONTRIBUTING.md.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

doxygen --version
mkdocs --version

# The check of the warnings and docs/DoxygenLayout.xml assume the Doxygen version that the dev container pins, DOXYGEN_VERSION in
# .devcontainer/Dockerfile: another version may warn (see "Documentation" in CONTRIBUTING.md).
PINNED_DOXYGEN=$(sed -n 's/^ARG DOXYGEN_VERSION=//p' .devcontainer/Dockerfile)
DOXYGEN=$(doxygen --version | cut -d ' ' -f 1)
OTHER_DOXYGEN=""
if [[ ${DOXYGEN} != "${PINNED_DOXYGEN}" ]]; then
  OTHER_DOXYGEN=" Doxygen ${DOXYGEN} is not the pinned version ${PINNED_DOXYGEN}, whose warnings may differ."
  echo "${OTHER_DOXYGEN# }" >&2
fi

mkdir -p build
rm -rf docs/api
doxygen Doxyfile
WARNINGS=$(grep -c ': warning: ' build/doxygen_warnings.log || true)
echo "Doxygen: ${WARNINGS} warnings."
if [[ -s build/doxygen_warnings.log ]]; then
  cat build/doxygen_warnings.log
  echo "Doxygen warned about the documentation, see build/doxygen_warnings.log above.${OTHER_DOXYGEN}" >&2
  exit 1
fi
# The Doxyfile's filter escapes the space after abbreviations in the doc comments, e.g. "e.g.\ ", so that they do not end the
# brief descriptions. Where Doxygen prints a comment as written, e.g. in a code span, the escape would show.
SHOWN_ESCAPES=$(grep -rliE '(e\.g|i\.e|eqs?)\.\\ ' docs/api --include='*.html' --exclude='*_source.html' || true)
if [[ -n ${SHOWN_ESCAPES} ]]; then
  echo "${SHOWN_ESCAPES}"
  echo "The API reference shows the escaped spaces of the Doxyfile's filter (INPUT_FILTER) in the pages above." >&2
  exit 1
fi

# The pages embed the examples (see pymdownx.snippets in mkdocs.yml), which GitHub cannot do for README.md: there, the code block
# after each comment `<!-- examples/<name>.cpp -->` is a copy of that example, which must not drift from it, and the README shows
# the same examples as the home page.
python3 - <<'EOF_PYTHON'
import pathlib
import re
import sys

readme = pathlib.Path("README.md").read_text()
markers = re.findall(r"<!-- (examples/\S+) -->", readme)
copies = dict(re.findall(r"<!-- (examples/\S+) -->\n\s*```cpp\n(.*?)```\n", readme, re.S))
embedded = re.findall(r'--8<-- "(examples/\S+)"', pathlib.Path("docs/index.md").read_text())
errors = [f"{path}: no ```cpp block after its comment" for path in markers if path not in copies]
errors += [f"{path}: no such file" for path in copies if not pathlib.Path(path).is_file()]
errors += [f"{path}: differs from the file" for path, code in copies.items()
           if pathlib.Path(path).is_file() and pathlib.Path(path).read_text() != code]
if markers != embedded:
    errors.append(f"README.md shows {markers}, but docs/index.md embeds {embedded}")
print(f"README.md: {len(markers)} copies of examples, {len(errors)} errors.")
if not markers or errors:
    sys.exit("Copy the examples into README.md again:\n" + "\n".join(errors or ["no copies found"]))
EOF_PYTHON

mkdocs build --strict
echo "The site is in build/site."
