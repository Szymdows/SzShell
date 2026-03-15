# Security Policy

## Supported Versions

The following versions of SzShell currently receive security updates:

| Version | Supported |
|---|---|
| 1.x (latest) | ✅ Yes |
| < 1.0 | ❌ No |

---

## Reporting a Vulnerability

**Please do not report security vulnerabilities through public GitHub issues, pull requests, or discussions.**

Publicly disclosing a vulnerability before it is patched puts all users of SzShell at risk. We ask that you follow responsible disclosure and report privately first.

### How to report

Send a description of the vulnerability by email to:

**szymdows-programming@outlook.com**

Please include as much of the following as you can:

- A clear description of the vulnerability and its potential impact
- The version of SzShell affected
- The platform you found it on (Windows / macOS / Linux)
- Step-by-step instructions to reproduce the issue
- Any proof-of-concept code or commands that demonstrate the problem
- Your suggested fix, if you have one (optional but appreciated)

### What to expect

- You will receive an acknowledgement within **72 hours**
- We will investigate and aim to release a fix within **14 days** for critical issues
- We will notify you when the fix has been released
- We are happy to credit you in the release notes if you wish

---

## Scope

The following are considered in scope for security reports:

- Command injection or unintended command execution
- Privilege escalation through SzShell
- Path traversal or unintended file access
- Insecure handling of environment variables or shell input
- Memory safety issues (buffer overflows, use-after-free, etc.)

The following are **out of scope**:

- Bugs that require physical access to the machine
- Issues in third-party libraries or tools that SzShell calls (report those upstream)
- Theoretical vulnerabilities with no practical exploit path

---

## Disclosure Policy

Once a fix is released, we will publish a summary of the vulnerability and credit the reporter (unless anonymity is requested). We follow a **90-day coordinated disclosure** timeline — if a fix is not released within 90 days of your report, you are free to disclose publicly.

---

Thank you for helping keep SzShell and its users safe.
