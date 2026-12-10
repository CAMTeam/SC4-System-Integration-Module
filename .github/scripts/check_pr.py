"""Checks a pull request against the rules of AGENTS.md section 7.

Usage: python check_pr.py <event.json> [<changed files>]

<event.json> is the pull_request event payload ($GITHUB_EVENT_PATH). The optional second argument is the output of
`git diff -z --name-only`: the files the PR adds or changes, separated by NUL bytes, so names with accents, quotes
or spaces arrive unchanged. The PR body is read from the payload, never from the command line, so its text is never
run by the shell.

Exit code 0 when every check passes, 1 otherwise. Errors are printed as GitHub Actions annotations.
"""

import json
import re
import sys

CHOICES = [
    "Created autonomously by AI, not reviewed by a human",
    "Created by AI, tested and reviewed by a human",
    "Created by a human, tested and validated by AI",
    "Created by a human with no AI input",
]
NO_AI = CHOICES[3]

# SC4 package files (DBPF): built by the tools/ scripts or made by third parties, never committed.
PACKAGE_EXTENSIONS = (".dat", ".sc4lot", ".sc4desc", ".sc4model")

# Answers that leave a required section empty in practice.
PLACEHOLDERS = {"", "-", "--", "n/a", "na", "none", "todo", "tbd", "wip", "...", "?"}


def clean(body):
    """Body without CRLF, HTML comments and fenced code blocks (headings or boxes inside them do not count)."""
    body = body.replace("\r\n", "\n")
    body = re.sub(r"<!--.*?-->", "", body, flags=re.S)
    return re.sub(r"^(```|~~~).*?^\1[^\n]*$", "", body, flags=re.S | re.M)


def section(body, title, stop_at_any_heading=False):
    """Text under the first heading named `title` (any level), up to the next heading of the same or a higher level,
    or up to the next heading of any level with stop_at_any_heading."""
    match = re.search(r"^(#+)[ \t]*" + re.escape(title) + r"[ \t]*:?[ \t]*$", body, flags=re.M | re.I)
    if not match:
        return None
    level = 6 if stop_at_any_heading else len(match.group(1))
    rest = body[match.end():]
    end = re.search(r"^#{1,%d}[ \t]" % level, rest, flags=re.M)
    return rest[: end.start()] if end else rest


def is_placeholder(text):
    return text is None or text.strip().strip(".").lower() in PLACEHOLDERS


def check_body(body):
    errors = []
    body = clean(body)

    boxes = section(body, "AI disclosure", stop_at_any_heading=True)
    if boxes is None:
        return ["The PR description has no 'AI disclosure' heading: use .github/pull_request_template.md."]

    checked = [c for c in CHOICES if re.search(r"^\s*[-*]\s*\[[xX]\]\s*" + re.escape(c), boxes, flags=re.M)]
    if len(checked) != 1:
        errors.append("'AI disclosure': check exactly one of the four boxes (%d checked)." % len(checked))

    if checked and checked[0] != NO_AI and is_placeholder(section(body, "Where AI was used and why")):
        errors.append("'Where AI was used and why': say which tool or model did which part, and why.")

    if is_placeholder(section(body, "Adversarial review")):
        errors.append("'Adversarial review': mandatory (AGENTS.md, workflow step 9). Say who reviewed the diff, "
                      "what they found and what was done about it.")

    return errors


def check_files(paths):
    return [
        "Do not commit SC4 package files (%s): change the tools/ script or its inputs instead." % p
        for p in paths
        if p.lower().endswith(PACKAGE_EXTENSIONS)
    ]


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    with open(argv[1], encoding="utf-8") as f:
        event = json.load(f)
    pull_request = event.get("pull_request") or {}

    errors = check_body(pull_request.get("body") or "")
    if len(argv) > 2:
        with open(argv[2], "rb") as f:
            paths = [p.decode("utf-8", "replace") for p in f.read().split(b"\0") if p]
        errors += check_files(paths)

    for e in errors:
        print("::error::" + e)
    if not errors:
        print("PR checks passed.")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
