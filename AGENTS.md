# Creation Texture

This project is generated from the Creation Suite shell template.

## Standing Engineering Rule — VFS and External Resources (December 18, 2026)

Issued by the Executive Director. It clarifies the storage and external-process rules; it does not replace them.

- **Application and user-created data:** All original projects, authored assets, generated content and project data must remain within the Djehuti VFS unless explicitly exported.
- **Third-party resources:** Libraries, model weights, dictionaries, dependencies and other supporting resources may reside on the conventional filesystem.
- **Installation and vendoring:** External utilities, archive extractors, package managers and installation processes are permitted.
- **Library integration:** External libraries must allow application data to be supplied and results recovered through interfaces compatible with our VFS architecture. Their own supporting resources are not subject to the VFS storage requirement.

Do not interpret this policy as a blanket prohibition against filesystem access or external processes.

## READ FIRST: owner requirements

**[docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) is the owner's requirements for this app. Read it before
changing anything here.** Where code disagrees with it, the code is wrong. Do not rename nodes, move
controls, or change workflows it describes without the owner's say-so. In short: no general asset browser;
an asset is always chosen through the node that uses it; selecting any node shows it in a dockable
Properties panel where every value editable in that situation is editable (no double-click).

## Intent

Keep this repo aligned with shared suite infrastructure:

- shared UI shell
- shared AI/service wiring
- shared asset and project-container model
- shared interop and registry rules

## Local Rules

- preserve the shared shell unless the project is intentionally diverging
- keep domain-specific behavior in `Source/` and `Language/`
- prefer consuming shared suite libraries over copying shared code locally

