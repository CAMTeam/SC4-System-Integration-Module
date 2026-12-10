"""Tests of check_pr.py. Run: python .github/scripts/test_check_pr.py"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_pr  # noqa: E402

with open(os.path.join(os.path.dirname(__file__), "..", "pull_request_template.md"), encoding="utf-8") as f:
    TEMPLATE = f.read()

AI_BOX = "- [ ] Created autonomously by AI, not reviewed by a human"
HUMAN_BOX = "- [ ] Created by a human with no AI input"


def filled(box, where="Claude wrote the code.", review="A second agent reviewed it; no findings."):
    body = TEMPLATE.replace(box, box.replace("[ ]", "[x]"))
    body = body.replace("### Where AI was used and why\n", "### Where AI was used and why\n\n" + where + "\n")
    return body.replace("## Adversarial review\n", "## Adversarial review\n\n" + review + "\n")


class BodyTests(unittest.TestCase):
    def test_empty_template_fails(self):
        errors = check_pr.check_body(TEMPLATE)
        self.assertTrue(any("exactly one" in e for e in errors))
        self.assertTrue(any("Adversarial review" in e for e in errors))

    def test_ai_box_with_where_and_review_passes(self):
        self.assertEqual(check_pr.check_body(filled(AI_BOX)), [])

    def test_ai_box_without_where_fails(self):
        errors = check_pr.check_body(filled(AI_BOX, where=""))
        self.assertTrue(any("Where AI was used" in e for e in errors))

    def test_no_ai_box_needs_no_where(self):
        self.assertEqual(check_pr.check_body(filled(HUMAN_BOX, where="")), [])

    def test_two_boxes_fail(self):
        body = filled(AI_BOX).replace(HUMAN_BOX, HUMAN_BOX.replace("[ ]", "[X]"))
        self.assertTrue(any("2 checked" in e for e in check_pr.check_body(body)))

    def test_comment_only_review_fails(self):
        errors = check_pr.check_body(filled(AI_BOX, review=""))
        self.assertTrue(any("Adversarial review" in e for e in errors))

    def test_crlf_body_passes(self):
        self.assertEqual(check_pr.check_body(filled(AI_BOX).replace("\n", "\r\n")), [])

    def test_missing_section_fails(self):
        self.assertTrue(check_pr.check_body("Just a description."))

    def test_box_under_where_is_not_counted(self):
        body = filled(AI_BOX, where="- [x] Created by a human with no AI input")
        self.assertFalse(any("checked" in e for e in check_pr.check_body(body)))

    def test_fake_section_in_code_block_is_ignored(self):
        fake = "```\n## AI disclosure\n- [x] Created by a human with no AI input\n```\n"
        errors = check_pr.check_body(fake + TEMPLATE)
        self.assertTrue(any("exactly one" in e for e in errors))

    def test_placeholder_answers_fail(self):
        for answer in ("TODO", "-", "n/a", "None."):
            errors = check_pr.check_body(filled(AI_BOX, review=answer))
            self.assertTrue(any("Adversarial review" in e for e in errors), answer)

    def test_heading_with_colon_is_found(self):
        body = filled(AI_BOX).replace("## Adversarial review\n", "## Adversarial review:\n")
        self.assertEqual(check_pr.check_body(body), [])


class FileTests(unittest.TestCase):
    def test_dat_files_fail(self):
        self.assertEqual(len(check_pr.check_files(["a/CAM_UI.dat", "b/X.DAT", "src/a.cpp"])), 2)

    def test_other_package_files_fail(self):
        self.assertEqual(len(check_pr.check_files(["lots/Park.SC4Lot", "x.sc4desc", "m.SC4Model"])), 3)

    def test_no_dat_passes(self):
        self.assertEqual(check_pr.check_files(["src/a.cpp", "tools/x/make.py"]), [])


if __name__ == "__main__":
    unittest.main()
