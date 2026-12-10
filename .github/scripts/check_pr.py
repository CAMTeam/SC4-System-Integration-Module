"""Checks a pull request against the rules of AGENTS.md section 7.

Usage: python check_pr.py <event.json> [<added files list>]

<event.json> is the pull_request event payload ($GITHUB_EVENT_PATH). The optional second argument is a file with
one path per line: the files the PR adds or changes. The PR body is read from the payload, never from the command
line, so its text is never run by the shell.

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


def strip_comments(text):
    return re.sub(r"<!--.*?-->", "", text, flags=re.S)


def section(body, title):
    """Text under a Markdown heading of any level, up to the next heading of the same or a higher level."""
    match = re.search(r"^(#+)\s*" + re.escape(title) + r"\s*$", body, flags=re.M | re.I)
    if not match:
        return None
    level = len(match.group(1))
    rest = body[match.end():]
    end = re.search(r"^#{1,%d}\s" % level, rest, flags=re.M)
    return rest[: end.start()] if end else rest


def check_body(body):
    errors = []
    body = strip_comments(body.replace("\r\n", "\n"))

    disclosure = section(body, "AI disclosure")
    if disclosure is None:
        return ["The PR description has no 'AI disclosure' section: use .github/pull_request_template.md."]

    checked = [c for c in CHOICES if re.search(r"^\s*[-*]\s*\[[xX]\]\s*" + re.escape(c), disclosure, flags=re.M)]
    if len(checked) != 1:
        errors.append("AI disclosure: check exactly one of the four boxes (%d checked)." % len(checked))

    if checked and checked[0] != NO_AI:
        where = section(body, "Where AI was used and why")
        if where is None or not where.strip():
            errors.append("AI disclosure: fill in 'Where AI was used and why'.")

    review = section(body, "Adversarial review")
    if review is None or not review.strip():
        errors.append("Fill in 'Adversarial review': it is mandatory (AGENTS.md, workflow step 9).")

    return errors


def check_files(paths):
    return [
        "Do not commit .dat files (%s): change the tools/ script or its inputs instead." % p
        for p in paths
        if p.lower().endswith(".dat")
    ]


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    with open(argv[1], encoding="utf-8") as f:
        event = json.load(f)
    body = (event.get("pull_request") or {}).get("body") or ""

    errors = check_body(body)
    if len(argv) > 2:
        with open(argv[2], encoding="utf-8") as f:
            errors += check_files([line.strip() for line in f if line.strip()])

    for e in errors:
        print("::error::" + e)
    if not errors:
        print("PR checks passed.")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
