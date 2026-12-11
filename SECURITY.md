# Security policy

## Supported versions

| Version | Supported |
| --- | --- |
| 0.1.x | Yes |

## Reporting a vulnerability

Please do not open a public issue for a security problem. Use GitHub's private
vulnerability reporting for this repository (Security → Advisories → Report a
vulnerability), or contact the maintainer listed in the repository profile.

Include:

- the affected version or commit;
- a minimal reproduction, if possible;
- the impact you believe the issue has;
- any suggested fix.

You will receive an acknowledgement when the report is triaged. There is no
bug bounty and no guaranteed response time, but valid reports are taken
seriously.

## Scope

Domkrat3D is a local desktop engine. Relevant issues include memory-safety bugs
when loading or generating assets, out-of-bounds reads in the renderer, and
crashes caused by malformed input to the public API. Vulnerabilities in Vulkan
drivers, GLFW or the operating system should be reported to the respective
projects.

## Disclosure

Please allow time for a fix before public disclosure. Credit is given in the
release notes unless you prefer to remain anonymous.
