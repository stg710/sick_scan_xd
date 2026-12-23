"""Shows the result of each single test on the summary page of a GitHub Actions run."""
import os
import unittest


class Result(unittest.TextTestResult):
    """Collects the state of each test in addition to the normal text output."""

    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.states = []

    def addSuccess(self, test):
        super().addSuccess(test)
        self.states.append((test, "✅ passed"))

    def addFailure(self, test, err):
        super().addFailure(test, err)
        self.states.append((test, "❌ failed"))

    def addError(self, test, err):
        super().addError(test, err)
        self.states.append((test, "❌ error"))

    def addSkip(self, test, reason):
        super().addSkip(test, reason)
        self.states.append((test, "⚠️ skipped"))

    def stopTestRun(self):
        super().stopTestRun()
        path = os.environ.get("GITHUB_STEP_SUMMARY")
        if path:
            with open(path, "a", encoding="utf-8") as summary:
                summary.write("| Test | Result |\n| --- | --- |\n")
                summary.writelines(f"| {test.id().removeprefix('__main__.')} | {state} |\n" for test, state in self.states)


RUNNER = unittest.TextTestRunner(verbosity=2, resultclass=Result)
