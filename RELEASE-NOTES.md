# Nhill 3.0.1 — notes de version / release notes

Version corrective de la 3.0.0 · API `v1` inchangée · schéma de base inchangé
(migrations 0001-0015, aucune nouvelle) · les applications 3.0.0 restent acceptées par le
serveur

## Français

**Pourquoi cette version** : un audit du code du serveur et des applications (lecture,
analyse statique, compilation avec AddressSanitizer et UndefinedBehaviorSanitizer, tests) a
trouvé des défauts réels ; ils sont corrigés et couverts par des tests. Détail :
`docs/fr/03-audit-securite.md` § 8 et `docs/fr/changelog.md`.

**Sécurité** :
- **cpp-httplib 0.67.0** intégré au serveur (`third_party/cpp-httplib`) à la place du paquet
  de la distribution : corrige le risque R1 (failles connues de cpp-httplib 0.14.3 d'Ubuntu
  24.04 et 0.18.7 de Debian 13). Le paquet `libcpp-httplib-dev` n'est plus nécessaire.
- Une notification n'est marquée lue que par qui peut la voir ; noms des fichiers
  téléchargés assainis.

**Corrections** :
- Journal d'activité en erreur 500 dès qu'un détail accentué dépassait 60 octets (et défaut
  semblable sur l'en-tête `User-Agent`, les rapports d'erreur, la description PayPal,
  l'erreur SMTP).
- Le serveur sortait avec le code 0 quand son port était déjà pris : systemd ne voyait pas
  la panne ; un second serveur lancé par erreur partageait le port avec le premier.
- Un e-mail lent pouvait partir deux fois ; erreurs 500 juste après un redémarrage de
  PostgreSQL.
- Photos de justificatifs de dépense acceptées jusqu'à 5 Mo.
- Applications : une coupure du réseau ou une erreur du serveur pendant le renouvellement de
  la session ne déconnecte plus l'utilisateur (caisse comprise).

**Mise à jour depuis 3.0.0** : sauvegarder la base et `NH_SECRET_KEY`, installer le paquet
serveur 3.0.1 puis les applications ; aucune migration n'est appliquée.

**Limites connues** (inchangées) : APK signé avec une clé de **débogage** (installable, non
publiable sur un magasin) ; installateurs Windows **non signés** ; risque R2 (Qt 6.5.3 sous
Windows et Android) atténué, décision attendue ; aucun déploiement réel sur le VPS de
production ; site `nhill.online` pas encore publié ; aucun audit externe ni test
d'intrusion. Nhill n'est pas un logiciel de facturation homologué par la DGI.

## English

**Why this version**: an audit of the server and application code (reading, static
analysis, build with AddressSanitizer and UndefinedBehaviorSanitizer, tests) found real
defects; they are fixed and covered by tests. Details: `docs/en/03-security-audit.md` § 8
and `docs/en/changelog.md`.

**Security**:
- **cpp-httplib 0.67.0** built into the server (`third_party/cpp-httplib`) instead of the
  distribution package: fixes risk R1 (known flaws of Ubuntu 24.04's cpp-httplib 0.14.3 and
  Debian 13's 0.18.7). The `libcpp-httplib-dev` package is no longer needed.
- A notification is marked as read only by someone who can see it; downloaded file names
  sanitised.

**Fixes**:
- Activity log answering 500 as soon as an accented detail exceeded 60 bytes (and a similar
  defect on the `User-Agent` header, error reports, the PayPal description, the SMTP error).
- The server exited with status 0 when its port was already taken: systemd did not see the
  failure; a second server started by mistake shared the port with the first one.
- A slow e-mail could be sent twice; 500 errors right after a PostgreSQL restart.
- Expense receipt photos accepted up to 5 MB.
- Applications: a network cut or a server error while the session is refreshed no longer
  signs the user out (till included).

**Upgrading from 3.0.0**: back up the database and `NH_SECRET_KEY`, install the 3.0.1
server package then the applications; no migration is applied.

**Known limits** (unchanged): APK signed with a **debug** key (installable, not publishable
on a store); Windows installers **not signed**; risk R2 (Qt 6.5.3 on Windows and Android)
mitigated, decision pending; no real deployment on the production VPS; `nhill.online`
website not published yet; no external audit or penetration test. Nhill is not invoicing
software certified by the DGI.
