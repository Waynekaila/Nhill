# cpp-httplib (copie intégrée / vendored copy)

| | |
|---|---|
| Projet / project | https://github.com/yhirose/cpp-httplib |
| Version | **0.67.0** (étiquette / tag `v0.67.0`, commit `7800c3dc5b33285cbb18baa5998de4ff7ef63515`, 18 novembre 2026) |
| Licence / license | MIT (`LICENSE`, copie inchangée / unchanged copy) |
| `httplib.h` SHA-256 | `3ec770608b295d12bf7bb6cca47f4b8249f6e15261e2587ba0b288f4bfc397ce` |
| `LICENSE` SHA-256 | `4b45cbe16d7b71b89ae6127e26e0d90a029198ca5e958ad8e3d0b8bbed364d8b` |

**FR** — Copie non modifiée de l'en-tête unique, utilisée par le serveur Nhill depuis la
version 3.0.1 à la place du paquet `libcpp-httplib-dev` de la distribution. Raison : le
paquet d'Ubuntu 24.04 (0.14.3) est touché par CVE-2025-46728 (corrigée en 0.20.1) et
CVE-2025-53629 (corrigée en 0.23.0), dont les correctifs ne sont publiés que par Ubuntu
Pro (risque R1 de l'audit de sécurité). Le serveur est ainsi construit avec la même version
sur Ubuntu 24.04 et Debian 13. Mise à jour : remplacer les deux fichiers par ceux d'une
nouvelle étiquette, puis mettre à jour ce tableau (version, commit, empreintes) et relancer
tous les tests du serveur.

**EN** — Unmodified copy of the single header, used by the Nhill server since 3.0.1
instead of the distribution's `libcpp-httplib-dev` package. Reason: the Ubuntu 24.04
package (0.14.3) is affected by CVE-2025-46728 (fixed in 0.20.1) and CVE-2025-53629
(fixed in 0.23.0), whose fixes are published by Ubuntu Pro only (risk R1 of the security
audit). The server is now built with the same version on Ubuntu 24.04 and Debian 13. To
update: replace both files with those of a newer tag, update this table (version, commit,
digests) and run every server test again.
