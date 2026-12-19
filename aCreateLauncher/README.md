# acreatelauncher

# TNE
## The Next Evolution in Desktop Application Interaction

**Create your launcher. Define its behaviour. Take control of your desktop.**

[![Platform](https://img.shields.io/badge/Platform-Linux-blue)](https://www.linux.org/)
[![License](https://img.shields.io/badge/License-GPL--2.0-green)](LICENSE)
[![Bash](https://img.shields.io/badge/Bash-Supported-yellow)](https://www.gnu.org/software/bash/)
[![Qt5](https://img.shields.io/badge/Qt-5-green)](https://www.qt.io/)
[![Qt6](https://img.shields.io/badge/Qt-6-green)](https://www.qt.io/)
[![Development](https://img.shields.io/badge/Status-In%20Development-orange)](https://ashersprograms.com/)

**Created by Gregory Wienands**

Part of **Ashers Programs**

---

## Introduction

acreatelauncher is the continuing evolution of the original
Create Launcher application.

Its purpose is to simplify the creation and configuration
of Linux desktop application launchers while providing
greater control over how applications are started and
managed.

Together with atoggle, acreatelauncher forms part of the
TNE initiative.

### TNE — The Next Evolution in Desktop Application Interaction

The objective is to make desktop application management
more intuitive, more flexible, and accessible to Linux
users regardless of their hardware or level of experience.

---

## Why Three Versions?

Not everyone owns a modern computer.

Not everyone has multiple processor cores, large amounts
of memory, or the latest graphical environment.

Many perfectly usable computers remain in service long
after mainstream software developers have stopped
considering their capabilities.

Some Linux users deliberately choose lightweight systems.

Others continue using older equipment because it meets
their needs, because of financial circumstances, or because
they simply enjoy keeping older hardware alive.

We believe those users deserve consideration too.

For this reason, acreatelauncher currently exists in three
implementations.

- Bash
- C++ / Qt5
- C++ / Qt6

Each implementation is intended to serve a different range
of hardware and software environments.

The long-term objective is to provide a consistent user
experience across all three implementations wherever
practical.

---

## Available Implementations

### Bash Edition

**Designed with older and resource-constrained systems in mind.**

The Bash implementation is intended to provide an option
for systems where installing a newer graphical framework
may be undesirable or impractical.

Target environments include:

- Single-core processors.
- Older desktop computers.
- Older laptops.
- Systems with limited available memory.
- Lightweight Linux distributions.
- Minimal Linux installations.
- Legacy hardware.
- Refurbished computers.

Potential advantages include:

- No application compilation required.
- Readily accessible source code.
- Straightforward modification.
- Compatibility with established shell environments.
- Reduced reliance on modern development frameworks.

The actual resource requirements depend on the external
utilities and graphical components used by the implementation.

**Development status:** Requires upgrading and further testing.

---

### Qt5 Edition

**Designed for established Linux installations and older
Qt-based desktop environments.**

The Qt5 implementation provides an alternative for systems
where Qt5 remains the preferred or available development
framework.

Target environments include:

- Older Linux distributions.
- Established Qt5 desktop environments.
- Systems without suitable Qt6 packages.
- Legacy installations that remain actively used.
- Computers where upgrading the complete desktop
  environment is unnecessary or impractical.

Potential advantages include:

- Compiled application executable.
- Integration with existing Qt5 installations.
- Familiar graphical behaviour.
- Compatibility with existing Qt5 development environments.

**Development status:** Requires upgrading and further testing.

---

### Qt6 Edition

**Designed for current and future Linux desktop environments.**

The Qt6 implementation represents the current primary
development version of acreatelauncher.

It provides the foundation for evaluating new functionality
and future interface improvements.

Target environments include:

- Modern Linux distributions.
- Current Qt6 desktop environments.
- Recently manufactured computers.
- Systems with current development libraries.
- Future Linux desktop installations.

Advantages include:

- Current Qt6 framework.
- Modern graphical application development.
- Compiled native executable.
- Access to current Qt development tools.
- Opportunities for continued graphical and functional
  improvements.

**Development status:** Vetted and under active development.

The Qt6 implementation is currently the only implementation
that has undergone the project's present vetting process.

---

## Development Status

| Feature | Bash | Qt5 | Qt6 |
|---|---|---|---|
| Existing implementation | Yes | Yes | Yes |
| Intended for older hardware | Primary target | Yes | Where supported |
| Intended for modern hardware | Where supported | Where supported | Primary target |
| Compilation required | No | Yes | Yes |
| Upgrade required | Yes | Yes | Ongoing development |
| Currently vetted | No | No | Yes |
| Automated test suite | Planned | Planned | Planned |
| Future development | Planned | Planned | Active |
| Project license | GPLv2 | GPLv2 | GPLv2 |

### Important Development Notice

acreatelauncher is currently under development.

Although three implementations exist, they should not
presently be considered functionally equivalent.

The Bash and Qt5 implementations require updating to
incorporate the latest improvements.

The Qt6 implementation is currently the only version
that has been vetted.

Future development will include upgrading the earlier
implementations and creating appropriate automated
test suites for each version.

The final method of distributing, maintaining, and
selecting between these implementations remains
under consideration.

---

## Hardware Compatibility Philosophy

### Keeping Older Computers Alive

One of the greatest advantages of Linux is its ability
to give older computers a useful second life.

A computer does not suddenly become useless because
a newer model has been released.

A single-core computer may still be perfectly capable
of performing the tasks required by its owner.

An older laptop may still provide access to education,
communication, entertainment, programming, writing,
and everyday productivity.

Our intention is to preserve that opportunity wherever
practical.

By maintaining different implementations of
acreatelauncher, we hope to provide users with the
ability to select software appropriate to their
existing hardware.

### Design Objectives

- Maintain consideration for older hardware.
- Avoid unnecessary dependency requirements.
- Provide alternatives for resource-constrained systems.
- Support established Linux installations.
- Continue development for modern systems.
- Minimize unnecessary hardware replacement.
- Encourage the reuse of existing computers.
- Preserve user choice.
- Reduce electronic waste where possible.

Hardware requirements and resource usage will be
evaluated as part of future testing.

---

## Integration with atoggle

acreatelauncher and atoggle are designed to complement
one another.

| Application | Responsibility |
|---|---|
| acreatelauncher | Create and configure application launchers. |
| atoggle | Control application execution and behaviour. |

Together, these applications allow users to define how
their desktop applications should respond when activated.

For example, a calculator launcher could use:

```bash
atoggle -p galculator
```

Clicking the launcher starts the calculator.

Clicking the same launcher again closes it.

Alternatively, the launcher could use:

```bash
atoggle -nO -p galculator
```

This requests a single calculator instance that starts
above other windows and can be activated again when
required.

### Traditional Application Launcher

```bash
galculator
```

### Toggle Application Launcher

```bash
atoggle -p galculator
```

### Single-Instance Application Launcher

```bash
atoggle -np galculator
```

### Always-on-Top Application Launcher

```bash
atoggle -nO -p galculator
```

The user determines the behaviour of the launcher.

---

## Backward Compatibility

acreatelauncher replaces the previous Create Launcher
utility within this project.

Maintaining compatibility with existing application
launchers is an important development objective.

Previously created application launchers should continue
to function wherever their original commands and
dependencies remain available.

Legacy atoggle command-line options have been retained
to support existing desktop links, application menus,
keyboard shortcuts, and scripts.

New application launchers should use the current
recommended command syntax.

---

## Future Development

The following development objectives are planned.

### Bash Implementation

- Review the existing source code.
- Update application functionality.
- Review external dependencies.
- Improve error handling.
- Improve compatibility with current atoggle options.
- Evaluate resource consumption.
- Test on single-core hardware.
- Create an automated test suite.

### Qt5 Implementation

- Review the existing source code.
- Incorporate applicable Qt6 improvements.
- Improve consistency between implementations.
- Review compatibility with established Qt5 installations.
- Improve error handling.
- Update build instructions.
- Create an automated test suite.

### Qt6 Implementation

- Continue active development.
- Refine the graphical interface.
- Improve application integration.
- Expand error handling.
- Evaluate accessibility.
- Improve documentation.
- Create an automated test suite.

### All Implementations

- Establish common functional requirements.
- Establish a consistent launcher configuration format.
- Review compatibility with existing desktop entries.
- Test application paths containing spaces.
- Test international and Unicode characters.
- Test unusual executable locations.
- Test invalid application commands.
- Test missing dependencies.
- Test file permissions.
- Test symbolic links.
- Test desktop entry generation.
- Test integration with atoggle.
- Evaluate Flatpak application launchers.
- Evaluate Snap application launchers.
- Evaluate AppImage application launchers.
- Evaluate X11 and Wayland environments.
- Develop distribution packaging.
- Establish common release procedures.
- Improve accessibility.
- Provide translation support.
- Measure startup time and memory consumption.

---

## Testing

Dedicated automated test suites are planned for each
implementation.

The intention is to establish a common set of behavioural
tests that can be applied to all three versions.

Additional implementation-specific tests will be created
where required.

### Planned Test Categories

| Test Category | Bash | Qt5 | Qt6 |
|---|:---:|:---:|:---:|
| Application startup | Planned | Planned | Planned |
| Launcher creation | Planned | Planned | Planned |
| Desktop file validation | Planned | Planned | Planned |
| Executable identification | Planned | Planned | Planned |
| Argument handling | Planned | Planned | Planned |
| Icon selection | Planned | Planned | Planned |
| File permissions | Planned | Planned | Planned |
| Error handling | Planned | Planned | Planned |
| atoggle integration | Planned | Planned | Planned |
| Legacy launcher compatibility | Planned | Planned | Planned |
| Resource consumption | Planned | Planned | Planned |
| Accessibility | Planned | Planned | Planned |

Test results will be used to identify differences,
improve reliability, and help determine the most
appropriate implementation for each environment.

---

## Contributing

Contributions are welcome from users and developers
of all experience levels.

We are particularly interested in hearing from people
who operate:

- Single-core computers.
- Older desktop computers.
- Older laptops.
- Low-memory systems.
- Refurbished computers.
- Lightweight Linux distributions.
- Qt5 desktop environments.
- Qt6 desktop environments.
- Alternative window managers.

Testing across a wide variety of hardware will help
ensure that the project remains useful to as many
people as possible.

### Ways to Contribute

- Application testing.
- Programming.
- Documentation.
- Translation.
- Artwork.
- Accessibility improvements.
- Performance evaluation.
- Distribution packaging.
- Bug reports.
- Feature suggestions.
- Hardware compatibility reports.

---

## License

Copyright © Gregory Wienands and respective contributors.

All three implementations of acreatelauncher are intended
to be distributed under the same license.

**GNU General Public License version 2**

SPDX-License-Identifier: GPL-2.0-only

This applies to the following project implementations:

- acreatelauncher — Bash
- acreatelauncher — C++ / Qt5
- acreatelauncher — C++ / Qt6

You are encouraged to:

- Use the software.
- Study the source code.
- Modify the software.
- Improve the software.
- Share it with others.
- Redistribute it.
- Package it for your Linux distribution.
- Include it in your Linux installations.
- Introduce it to new Linux users.

Please retain the original copyright notices, license
information, and contributor acknowledgements.

Redistribution and modification must comply with the
GNU General Public License version 2.

Third-party components remain subject to their respective
licenses.

This software is distributed in the hope that it will
be useful, but WITHOUT ANY WARRANTY, without even the
implied warranty of MERCHANTABILITY or FITNESS FOR
A PARTICULAR PURPOSE.

See the [LICENSE](LICENSE) file for the complete terms.

https://www.gnu.org/licenses/old-licenses/gpl-2.0.html

---

## Acknowledgements

acreatelauncher is part of a much larger history of
Linux development, community participation, and
open-source collaboration.

The ability to examine existing software, learn from it,
improve it, and share those improvements with others
is one of the greatest strengths of the Linux community.

This project would not be possible without the work
of countless individuals who have contributed their
time, knowledge, creativity, and experience.

### Project Author and Developer

**Gregory Wienands**

Ashers Programs

https://ashersprograms.com/

### Original Create Launcher

Special acknowledgement is extended to the original
authors, developers, contributors, and maintainers
of Create Launcher.

Their work provided the foundation and inspiration
for the continued development of acreatelauncher.

All applicable original copyright notices and contributor
acknowledgements are to be preserved.

### Artistic and Programming Assistance

**ChatGPT — OpenAI**

AI-assisted contributions include:

- Programming assistance.
- Application development consultation.
- Creative design assistance.
- Documentation.
- Software analysis.
- Testing strategy.
- Development planning.

### Linux Communities

Special appreciation is extended to the communities
and developers associated with:

- antiX Linux
- MX Linux
- Debian GNU/Linux
- The GNU Project
- The Linux kernel
- The Free Software Foundation
- The Qt Project
- GNU Bash
- freedesktop.org
- The wider free and open-source software community

### Acknowledgement of Earlier Work

We also acknowledge the contributions of the developers
whose previous work on desktop utilities, application
launchers, Conky management, and application toggling
helped inspire the broader TNE initiative.

The original contributors associated with the atoggle
project include:

- Kerry
- anticapitalista
- secipolla
- dolphin oracle
- fehlix

Their contributions to the associated application
management software are gratefully acknowledged.

### Testers and Users

Thank you to everyone who takes the time to install,
evaluate, test, criticize, improve, document, or
recommend this software.

Particular appreciation is extended to those who
continue using and maintaining older computers.

Your experiences help ensure that software development
remains accessible to people with different needs,
different resources, and different hardware.

---

## A Personal Message from the Author

I would love to see this software available on every
Linux desktop in the world.

Whether you have a brand-new computer with the latest
processor or an older single-core machine that you
have managed to keep running for years, you should
have the opportunity to enjoy your Linux desktop.

You should not have to purchase a new computer simply
because someone decided that your existing computer
was no longer worth supporting.

If you find this software useful, share it.

If you can improve it, improve it.

If you maintain a Linux distribution, consider
including it.

If you repair or refurbish computers, consider
introducing it to their new owners.

If you teach Linux, show people what they can do
with it.

All I ask is that you remember where it came from,
respect the freedoms under which it was released,
and keep the names of those who contributed to it
in the mix.

Linux has provided us with an extraordinary opportunity
to learn, create, experiment, and share.

This is one way of giving something back.

**Gregory Wienands**

---

# TNE

## The Next Evolution in Desktop Application Interaction

### Your computer. Your desktop. Your choice.

**Keeping older computers useful while developing for the future.**

**Made for Linux. Shared with the world.**