<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="fr_FR">
<context>
    <name>EMailAccountProbe</name>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="145"/>
        <source>Could not connect, and the reason is not known.</source>
        <translation>Connexion impossible, raison inconnue.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="153"/>
        <source>Check the user name and password.</source>
        <translation>Vérifiez le nom d&apos;utilisateur et le mot de passe.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="156"/>
        <source>Check the server address for a typo.</source>
        <translation>Vérifiez si l&apos;adresse du serveur contient une faute de frappe.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="160"/>
        <source>The address resolves but nothing answered. Check the connection type, and whether the server is reachable from here.</source>
        <translation>L&apos;adresse se résout mais rien n&apos;a répondu. Vérifiez le type de connexion et si le serveur est joignable depuis ici.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="166"/>
        <source>The server&apos;s certificate is not signed by an authority this computer trusts. If you run this server yourself, you can choose to trust its certificate.</source>
        <translation>Le certificat du serveur n&apos;est pas signé par une autorité à laquelle cet ordinateur fait confiance. Si vous exécutez ce serveur vous-même, vous pouvez choisir de faire confiance à son certificat.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="172"/>
        <source>The server&apos;s certificate is expired or not yet valid. Check the clock on both machines before anything else.</source>
        <translation>Le certificat du serveur est expiré ou pas encore valide. Vérifiez l&apos;horloge des deux machines avant toute autre chose.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="177"/>
        <source>The server&apos;s certificate is for a different host. Check the server address.</source>
        <translation>Le certificat du serveur est pour un hôte différent. Vérifiez l&apos;adresse du serveur.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="182"/>
        <source>The server would not start an encrypted session. Nothing was sent to it.</source>
        <translation>Le serveur n&apos;a pas démarré de session chiffrée. Rien ne lui a été envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="186"/>
        <source>The encrypted connection could not be established.</source>
        <translation>La connexion chiffrée n&apos;a pas pu être établie.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="189"/>
        <source>The server stopped answering. Try again.</source>
        <translation>Le serveur a cessé de répondre. Réessayez.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="192"/>
        <source>This is a fault in GpgFrontend rather than in the server.</source>
        <translation>C&apos;est un défaut de GpgFrontend plutôt que du serveur.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="201"/>
        <source>This may be temporary. Try again.</source>
        <translation>Cela peut être temporaire. Réessayez.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="226"/>
        <source>This server presented a certificate that no authority vouches for. That is normal for a server you run yourself, and it is also what an interception looks like.

%1
SHA-256: %2

Trust this exact certificate for this account? Any other certificate, including a later replacement of this one, will still be refused.</source>
        <translation>Ce serveur a présenté un certificat qu&apos;aucune autorité ne cautionne. C&apos;est normal pour un serveur que vous gérez vous-même, et c&apos;est aussi à quoi ressemble une interception.

%1
SHA-256: %2

Faire confiance à ce certificat exact pour ce compte ? Tout autre certificat, y compris un remplacement ultérieur de celui-ci, sera toujours refusé.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="232"/>
        <source>(no certificate details)</source>
        <translation>(aucun détail de certificat)</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="235"/>
        <source>Trust This Certificate?</source>
        <translation>Faire confiance à ce certificat ?</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="338"/>
        <source>Connected successfully.</source>
        <translation>Connexion réussie.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="341"/>
        <source>Stopped.</source>
        <translation>Arrêté.</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="157"/>
        <source>The server does not offer signing in with a password, so none was sent. Check whether the provider has a different server for mail programs.</source>
        <translation>Le serveur ne propose pas de connexion par mot de passe, aucun n&apos;a donc été envoyé. Vérifiez si le fournisseur a un autre serveur pour les logiciels de messagerie.</translation>
    </message>
</context>
<context>
    <name>EMailAccountSettingsPage</name>
    <message>
        <location filename="../EMailAccountForm.cpp" line="39"/>
        <source>TLS (recommended)</source>
        <translation>TLS (recommandé)</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="43"/>
        <location filename="../EMailAccountForm.cpp" line="89"/>
        <source>STARTTLS</source>
        <translation>STARTTLS</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="47"/>
        <source>None (this machine only)</source>
        <translation>Aucun (cette machine uniquement)</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="78"/>
        <source>No server set</source>
        <translation>Aucun serveur défini</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="85"/>
        <source>TLS</source>
        <translation>TLS</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="92"/>
        <source>No encryption</source>
        <translation>Aucun chiffrement</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="96"/>
        <source>%1 · %2 · port %3</source>
        <translation>%1 · %2 · port %3</translation>
    </message>
    <message>
        <source>Identity</source>
        <translation type="vanished">Identité</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="255"/>
        <source>Optional</source>
        <translation>Facultatif</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="365"/>
        <source>Display name</source>
        <translation>Nom affiché</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="366"/>
        <source>Email address</source>
        <translation>Adresse e-mail</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="267"/>
        <source>Reply-To</source>
        <translation>Répondre à</translation>
    </message>
    <message>
        <source>Receiving (IMAP)</source>
        <translation type="vanished">Réception (IMAP)</translation>
    </message>
    <message>
        <source>Sending (SMTP)</source>
        <translation type="vanished">Envoi (SMTP)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="164"/>
        <source>Use this account to receive</source>
        <translation>Utiliser ce compte pour recevoir</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="164"/>
        <source>Use this account to send</source>
        <translation>Utiliser ce compte pour envoyer</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="186"/>
        <source>Server</source>
        <translation>Serveur</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="187"/>
        <source>Connection</source>
        <translation>Connexion</translation>
    </message>
    <message>
        <source>Username</source>
        <translation type="vanished">Nom d&apos;utilisateur</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="221"/>
        <source>Test Connection</source>
        <translation>Tester la connexion</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="265"/>
        <source>Discovered automatically</source>
        <translation>Découvert automatiquement</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="270"/>
        <source>Sent folder</source>
        <translation>Dossier des éléments envoyés</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="222"/>
        <source>Stop</source>
        <translation>Arrêter</translation>
    </message>
    <message>
        <source>Add</source>
        <translation type="vanished">Ajouter</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="684"/>
        <source>Remove</source>
        <translation>Supprimer</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="668"/>
        <source>Set as Default</source>
        <translation>Définir par défaut</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="670"/>
        <source>The account offered first when sending, and the one used when nothing else is chosen.</source>
        <translation>Le compte proposé en premier lors de l&apos;envoi, et celui utilisé lorsqu&apos;aucun autre n&apos;est choisi.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="106"/>
        <source>No mail accounts yet</source>
        <translation>Aucun compte de messagerie pour l&apos;instant</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="112"/>
        <source>An account is needed only to fetch and send messages. Everything else in GpgFrontend works without one.</source>
        <translation>Un compte n&apos;est nécessaire que pour récupérer et envoyer des messages. Tout le reste dans GpgFrontend fonctionne sans compte.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="117"/>
        <source>Add an Account</source>
        <translation>Ajouter un compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="367"/>
        <source>Password</source>
        <translation>Mot de passe</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="333"/>
        <source>Leave blank to keep the stored one</source>
        <translation>Laissez vide pour conserver celui qui est enregistré.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="145"/>
        <source>Add Account...</source>
        <translation>Ajouter un compte...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="192"/>
        <source>Not tested</source>
        <translation>Non testé</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="212"/>
        <source>Servers</source>
        <translation>Serveurs</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="259"/>
        <source>Empty: send without signing in</source>
        <translation>Vide : envoyer sans s&apos;authentifier</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="268"/>
        <source>Incoming user name</source>
        <translation>Nom d&apos;utilisateur entrant</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="269"/>
        <source>Outgoing user name</source>
        <translation>Nom d&apos;utilisateur sortant</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="292"/>
        <source>Advanced</source>
        <translation>Avancé</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="324"/>
        <source>Account</source>
        <translation>Compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="372"/>
        <source>Signing in through a provider&apos;s own web page (OAuth2) is not supported yet. If your provider requires it, create an app-specific password and use that here.</source>
        <translation>La connexion via la page web du fournisseur (OAuth2) n&apos;est pas encore prise en charge. Si votre fournisseur l&apos;exige, créez un mot de passe spécifique à l&apos;application et utilisez-le ici.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="454"/>
        <source>Mail Accounts Not Saved</source>
        <translation>Comptes de messagerie non enregistrés</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="456"/>
        <source>These accounts were set up by a newer version of GpgFrontend, so this version did not read them and has not changed them.

Your accounts are still there. Use the newer version to edit them.</source>
        <translation>Ces comptes ont été configurés par une version plus récente de GpgFrontend. Cette version ne les a donc pas lus et ne les a pas modifiés.

Vos comptes sont toujours là. Utilisez la version plus récente pour les modifier.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="460"/>
        <source>The stored mail accounts could not be read, so this version has not changed them.

Nothing has been lost. If this keeps happening, the stored list may need to be removed by hand.</source>
        <translation>Les comptes de messagerie enregistrés n&apos;ont pas pu être lus. Cette version ne les a donc pas modifiés.

Rien n&apos;a été perdu. Si cela se reproduit, la liste enregistrée devra peut-être être supprimée manuellement.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="511"/>
        <location filename="../EMailAccountSettingsPage.cpp" line="519"/>
        <source>Untitled account</source>
        <translation>Compte sans titre</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="521"/>
        <source>%1 (default)</source>
        <translation>%1 (par défaut)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="580"/>
        <source>Disabled: not offered for sending or fetching until it is enabled again.</source>
        <translation>Désactivé : non proposé pour l&apos;envoi ou la réception tant qu&apos;il n&apos;est pas réactivé.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="622"/>
        <source>Remove Account</source>
        <translation>Supprimer le compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="623"/>
        <source>Remove %1?

Its stored password is forgotten as well. This cannot be undone once you press OK in this dialog.</source>
        <translation>Supprimer %1 ?

Son mot de passe enregistré sera également oublié. Cette action ne peut pas être annulée une fois que vous avez cliqué sur OK dans cette boîte de dialogue.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="680"/>
        <source>Disable</source>
        <translation>Désactiver</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="680"/>
        <source>Enable</source>
        <translation>Activer</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="804"/>
        <source>This account needs an e-mail address.</source>
        <translation>Ce compte nécessite une adresse e-mail.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="807"/>
        <source>&quot;%1&quot; does not look like an e-mail address.</source>
        <translation>« %1 » ne ressemble pas à une adresse e-mail.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="811"/>
        <source>Receiving is turned on but no server is set.</source>
        <translation>La réception est activée mais aucun serveur n&apos;est configuré.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="814"/>
        <source>Sending is turned on but no server is set.</source>
        <translation>L&apos;envoi est activé mais aucun serveur n&apos;est configuré.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="818"/>
        <source>Turn on receiving, sending, or both. An account that does neither cannot be used.</source>
        <translation>Activez la réception, l&apos;envoi ou les deux. Un compte qui ne fait ni l&apos;un ni l&apos;autre ne peut pas être utilisé.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="823"/>
        <source>Another account already uses this address. They cannot be told apart wherever accounts are offered.</source>
        <translation>Un autre compte utilise déjà cette adresse. Ils ne peuvent pas être distingués où que les comptes soient proposés.</translation>
    </message>
    <message>
        <source>Another account already uses this address. They cannot be told apart where accounts are offered.</source>
        <translation type="vanished">Un autre compte utilise déjà cette adresse. Ils ne peuvent pas être distingués là où les comptes sont proposés.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="845"/>
        <source>Port %1</source>
        <translation>Port %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1068"/>
        <source>Receiving server</source>
        <translation>Serveur de réception</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1068"/>
        <source>Sending server</source>
        <translation>Serveur d&apos;envoi</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1070"/>
        <source>Trusting one certificate: %1 &amp;nbsp; &lt;a href=&quot;forget&quot;&gt;Stop trusting it&lt;/a&gt;</source>
        <translation>Certificat approuvé : %1 &amp;nbsp; &lt;a href=&quot;forget&quot;&gt;Cesser de lui faire confiance&lt;/a&gt;</translation>
    </message>
    <message>
        <source>Check the user name and password.</source>
        <translation type="vanished">Vérifiez le nom d&apos;utilisateur et le mot de passe.</translation>
    </message>
    <message>
        <source>Check the server address for a typo.</source>
        <translation type="vanished">Vérifiez si l&apos;adresse du serveur contient une faute de frappe.</translation>
    </message>
    <message>
        <source>The address resolves but nothing answered. Check the connection type, and whether the server is reachable from here.</source>
        <translation type="vanished">L&apos;adresse se résout mais rien n&apos;a répondu. Vérifiez le type de connexion et si le serveur est joignable depuis ici.</translation>
    </message>
    <message>
        <source>The server&apos;s certificate is not signed by an authority this computer trusts. If you run this server yourself, you can choose to trust its certificate.</source>
        <translation type="vanished">Le certificat du serveur n&apos;est pas signé par une autorité à laquelle cet ordinateur fait confiance. Si vous exécutez ce serveur vous-même, vous pouvez choisir de faire confiance à son certificat.</translation>
    </message>
    <message>
        <source>The server&apos;s certificate is expired or not yet valid. Check the clock on both machines before anything else.</source>
        <translation type="vanished">Le certificat du serveur est expiré ou pas encore valide. Vérifiez l&apos;horloge des deux machines avant toute autre chose.</translation>
    </message>
    <message>
        <source>The server&apos;s certificate is for a different host. Check the server address.</source>
        <translation type="vanished">Le certificat du serveur est pour un hôte différent. Vérifiez l&apos;adresse du serveur.</translation>
    </message>
    <message>
        <source>The server would not start an encrypted session. Nothing was sent to it.</source>
        <translation type="vanished">Le serveur n&apos;a pas démarré de session chiffrée. Rien ne lui a été envoyé.</translation>
    </message>
    <message>
        <source>The encrypted connection could not be established.</source>
        <translation type="vanished">La connexion chiffrée n&apos;a pas pu être établie.</translation>
    </message>
    <message>
        <source>The server stopped answering. Try again.</source>
        <translation type="vanished">Le serveur a cessé de répondre. Réessayez.</translation>
    </message>
    <message>
        <source>This is a fault in GpgFrontend rather than in the server.</source>
        <translation type="vanished">C&apos;est un défaut de GpgFrontend plutôt que du serveur.</translation>
    </message>
    <message>
        <source>This may be temporary. Try again.</source>
        <translation type="vanished">Cela peut être temporaire. Réessayez.</translation>
    </message>
    <message>
        <source>This server presented a certificate that no authority vouches for. That is normal for a server you run yourself, and it is also what an interception looks like.

%1
SHA-256: %2

Trust this exact certificate for this account? Any other certificate, including a later replacement of this one, will still be refused.</source>
        <translation type="vanished">Ce serveur a présenté un certificat qu&apos;aucune autorité ne cautionne. C&apos;est normal pour un serveur que vous gérez vous-même, et c&apos;est aussi à quoi ressemble une interception.

%1
SHA-256: %2

Faire confiance à ce certificat exact pour ce compte ? Tout autre certificat, y compris un remplacement ultérieur de celui-ci, sera toujours refusé.</translation>
    </message>
    <message>
        <source>(no certificate details)</source>
        <translation type="vanished">(aucun détail de certificat)</translation>
    </message>
    <message>
        <source>Trust This Certificate?</source>
        <translation type="vanished">Faire confiance à ce certificat ?</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1032"/>
        <source>Certificate trusted for this account. Test again to confirm.</source>
        <translation>Certificat approuvé pour ce compte. Testez à nouveau pour confirmer.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="972"/>
        <source>Enter a server address first.</source>
        <translation>Saisissez d&apos;abord une adresse de serveur.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="583"/>
        <source>Default account</source>
        <translation>Compte par défaut</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="976"/>
        <source>Enter a password first.</source>
        <translation>Saisissez d&apos;abord un mot de passe.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="979"/>
        <source>Testing...</source>
        <translation>Test...</translation>
    </message>
    <message>
        <source>Stopped.</source>
        <translation type="vanished">Arrêté.</translation>
    </message>
    <message>
        <source>Connected successfully.</source>
        <translation type="vanished">Connexion réussie.</translation>
    </message>
    <message>
        <source>Could not connect, and the reason is not known.</source>
        <translation type="vanished">Connexion impossible, raison inconnue.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="347"/>
        <source>Choose...</source>
        <translation>Choisir…</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="349"/>
        <source>Choose the key that signs mail sent from this account.</source>
        <translation>Choisissez la clé qui signe les e-mails envoyés depuis ce compte.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="350"/>
        <source>Clear</source>
        <translation>Retirer</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="368"/>
        <source>Signing key</source>
        <translation>Clé de signature</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1100"/>
        <source>None</source>
        <translation>Aucune</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1114"/>
        <source>%1 (not in this key database)</source>
        <translation>%1 (absente de cette base de données de clés)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1117"/>
        <source>%1 (subkey %2)</source>
        <translation>%1 (sous-clé %2)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1119"/>
        <source>%1 (%2)</source>
        <translation>%1 (%2)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="506"/>
        <source>Password Not Saved</source>
        <translation>Mot de passe non enregistré</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="507"/>
        <source>The password for %1 could not be stored, so the account cannot sign in. Enter it again in Settings, under Mail Accounts.</source>
        <translation>Le mot de passe de %1 n&apos;a pas pu être enregistré, le compte ne peut donc pas se connecter. Saisissez-le à nouveau dans Paramètres, sous Comptes de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="845"/>
        <source>Sending signs in with a user name, and a password is never sent without encryption. Choose TLS or STARTTLS, or clear the user name to send without signing in.</source>
        <translation>L&apos;envoi se connecte avec un nom d&apos;utilisateur, et un mot de passe n&apos;est jamais envoyé sans chiffrement. Choisissez TLS ou STARTTLS, ou effacez le nom d&apos;utilisateur pour envoyer sans vous connecter.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1252"/>
        <location filename="../EMailAccountSettingsPage.cpp" line="1311"/>
        <source>No address yet</source>
        <translation>Aucune adresse pour l&apos;instant</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailAccountSettingsPage.cpp" line="1256"/>
        <source>Also sends as %n other address(es).</source>
        <translation>
            <numerusform>Envoie aussi en tant que %n autre adresse.</numerusform>
            <numerusform>Envoie aussi en tant que %n autres adresses.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1266"/>
        <source>%1: key not usable: %2</source>
        <translation>%1 : clé non utilisable : %2</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1311"/>
        <source>%1 (main)</source>
        <translation>%1 (principale)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1313"/>
        <source>Its own key</source>
        <translation>Sa propre clé</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1316"/>
        <source>The account&apos;s key</source>
        <translation>La clé du compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1333"/>
        <source>Addresses</source>
        <translation>Adresses</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1340"/>
        <source>Addresses of %1</source>
        <translation>Adresses de %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1345"/>
        <source>The addresses this account sends as, its own first. The From field of a message offers them all, each signing with the key shown. Double-click an address to edit it.</source>
        <translation>Les adresses avec lesquelles ce compte envoie, la sienne en premier. Le champ De d&apos;un message les propose toutes, chacune signant avec la clé indiquée. Double-cliquez sur une adresse pour la modifier.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1359"/>
        <source>Address</source>
        <translation>Adresse</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1359"/>
        <source>Name</source>
        <translation>Nom</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1359"/>
        <source>Signs with</source>
        <translation>Signe avec</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1385"/>
        <source>Add Address...</source>
        <translation>Ajouter une adresse...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1390"/>
        <source>More actions for the selected address</source>
        <translation>Plus d&apos;actions pour l&apos;adresse sélectionnée</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1471"/>
        <source>Edit...</source>
        <translation>Modifier...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1472"/>
        <source>Signing Key...</source>
        <translation>Clé de signature...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1475"/>
        <source>Clear Signing Key</source>
        <translation>Effacer la clé de signature</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1494"/>
        <source>Enter an address such as name@example.org.</source>
        <translation>Saisissez une adresse telle que name@example.org.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1497"/>
        <source>This is the account&apos;s own address.</source>
        <translation>Il s&apos;agit de l&apos;adresse du compte lui-même.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1501"/>
        <source>This account already sends as this address.</source>
        <translation>Ce compte envoie déjà avec cette adresse.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1508"/>
        <source>The account %1 already sends as this address.</source>
        <translation>Le compte %1 envoie déjà avec cette adresse.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1529"/>
        <source>Add Address</source>
        <translation>Ajouter une adresse</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1529"/>
        <source>Edit Address</source>
        <translation>Modifier l&apos;adresse</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1535"/>
        <source>Edit this address</source>
        <translation>Modifier cette adresse</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1536"/>
        <source>A name left empty is the account&apos;s display name.</source>
        <translation>Un nom laissé vide correspond au nom affiché du compte.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1538"/>
        <source>Add an address</source>
        <translation>Ajouter une adresse</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1540"/>
        <source>Another address this account sends as. The From field of a message offers it.</source>
        <translation>Une autre adresse d&apos;envoi de ce compte. Elle est proposée dans le champ De d&apos;un message.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1543"/>
        <source>Change the account&apos;s address</source>
        <translation>Changer l’adresse du compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1545"/>
        <source>The address this account sends as first. It goes by the account&apos;s display name.</source>
        <translation>L&apos;adresse avec laquelle ce compte envoie en priorité. Elle apparaît sous le nom affiché du compte.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1561"/>
        <source>Email address:</source>
        <translation>Adresse e-mail :</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1566"/>
        <source>The account&apos;s display name</source>
        <translation>Nom affiché du compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1570"/>
        <source>Display name:</source>
        <translation>Nom affiché :</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1586"/>
        <source>Save</source>
        <translation>Enregistrer</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="133"/>
        <source>%1, key not usable: %2</source>
        <translation>%1, clé inutilisable : %2</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="409"/>
        <source>Unchanged if left blank</source>
        <translation>Inchangé si laissé vide</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="427"/>
        <source>Addresses...</source>
        <translation>Adresses...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="429"/>
        <source>The addresses this account sends as and the keys they sign with.</source>
        <translation>Les adresses avec lesquelles ce compte envoie et les clés avec lesquelles il signe.</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="444"/>
        <source>Also encrypt to my own key</source>
        <translation>Chiffrer aussi pour ma propre clé</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="446"/>
        <source>So you can read what you sent and your drafts.</source>
        <translation>Ainsi, vous pouvez lire ce que vous avez envoyé et vos brouillons.</translation>
    </message>
</context>
<context>
    <name>EMailAccountWizard</name>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="134"/>
        <source>Add Account</source>
        <translation>Ajouter un compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <source>Account</source>
        <translation>Compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <source>Check</source>
        <translation>Vérifier</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="142"/>
        <source>Add Mail Account</source>
        <translation>Ajouter un compte de messagerie</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="187"/>
        <source>Your Account</source>
        <translation>Votre compte</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="196"/>
        <source>for example: Alice Liddell</source>
        <translation>par exemple : Alice Liddell</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="200"/>
        <source>for example: alice@example.org</source>
        <translation>par exemple : alice@example.org</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="210"/>
        <source>Your name</source>
        <translation>Votre nom</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="211"/>
        <source>Email address</source>
        <translation>Adresse e-mail</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="213"/>
        <source>Password</source>
        <translation>Mot de passe</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="222"/>
        <source>Signing in through a provider&apos;s own web page (OAuth2) is not supported yet. If your provider requires it, create an app-specific password and use that here.</source>
        <translation>La connexion via la page web du fournisseur (OAuth2) n&apos;est pas encore prise en charge. Si votre fournisseur l&apos;exige, créez un mot de passe spécifique à l&apos;application et utilisez-le ici.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="273"/>
        <source>Looking up the servers for %1...</source>
        <translation>Recherche des serveurs pour %1...</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <location filename="../EMailAccountWizard.cpp" line="328"/>
        <source>Servers</source>
        <translation>Serveurs</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="343"/>
        <source>Send and receive</source>
        <translation>Envoyer et recevoir</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="344"/>
        <source>Receive only</source>
        <translation>Recevoir uniquement</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="345"/>
        <source>Send only</source>
        <translation>Envoi uniquement</translation>
    </message>
    <message>
        <source>Receiving (IMAP)</source>
        <translation type="vanished">Réception (IMAP)</translation>
    </message>
    <message>
        <source>Sending (SMTP)</source>
        <translation type="vanished">Envoi (SMTP)</translation>
    </message>
    <message>
        <source>Test Connection</source>
        <translation type="vanished">Tester la connexion</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="509"/>
        <source>Stop</source>
        <translation>Arrêter</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="489"/>
        <source>Connection Check</source>
        <translation>Vérification de la connexion</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <location filename="../EMailAccountWizard.cpp" line="551"/>
        <source>Review</source>
        <translation>Récapitulatif</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="188"/>
        <source>GpgFrontend finds the servers from your address.</source>
        <translation>GpgFrontend trouve les serveurs à partir de votre adresse.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="292"/>
        <location filename="../EMailAccountWizard.cpp" line="462"/>
        <source>Incoming mail (IMAP)</source>
        <translation>Courrier entrant (IMAP)</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="292"/>
        <location filename="../EMailAccountWizard.cpp" line="462"/>
        <source>Outgoing mail (SMTP)</source>
        <translation>Courrier sortant (SMTP)</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="311"/>
        <source>Server address</source>
        <translation>Adresse du serveur</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="312"/>
        <source>Security</source>
        <translation>Sécurité</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="329"/>
        <source>Check the servers this account will use.</source>
        <translation>Vérifiez les serveurs que ce compte utilisera.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="335"/>
        <source>Use this account to</source>
        <translation>Utiliser ce compte pour</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="357"/>
        <source>Edit</source>
        <translation>Modifier</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="358"/>
        <source>Edit servers</source>
        <translation>Modifier les serveurs</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="360"/>
        <location filename="../EMailAccountWizard.cpp" line="372"/>
        <source>Server settings</source>
        <translation>Paramètres du serveur</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="369"/>
        <source>Done</source>
        <translation>Terminé</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="370"/>
        <source>Done editing servers</source>
        <translation>Modification des serveurs terminée</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="382"/>
        <source>Incoming (IMAP)</source>
        <translation>Entrant (IMAP)</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="383"/>
        <source>Outgoing (SMTP)</source>
        <translation>Sortant (SMTP)</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="385"/>
        <source>Login usernames</source>
        <translation>Noms d&apos;utilisateur de connexion</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="490"/>
        <source>GpgFrontend signs in to each server without sending or changing anything.</source>
        <translation>GpgFrontend se connecte à chaque serveur sans rien envoyer ni modifier.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="553"/>
        <source>The account is saved when you press Add Account.</source>
        <translation>Le compte est enregistré lorsque vous appuyez sur Ajouter un compte.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="554"/>
        <source>Nothing is saved until you press OK in the Settings window.</source>
        <translation>Rien n&apos;est enregistré tant que vous n&apos;appuyez pas sur OK dans la fenêtre Paramètres.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="561"/>
        <source>Use as the default account</source>
        <translation>Utiliser comme compte par défaut</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="563"/>
        <source>The account offered first when sending, and the one used when nothing else is chosen.</source>
        <translation>Le compte proposé en premier lors de l&apos;envoi, et celui utilisé lorsqu&apos;aucun autre n&apos;est choisi.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="575"/>
        <source>As your only account, this becomes the default one.</source>
        <translation>Comme c&apos;est votre seul compte, il devient celui par défaut.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="638"/>
        <source>This does not look like an email address.</source>
        <translation>Cela ne ressemble pas à une adresse e-mail.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="647"/>
        <source>Another account already uses this address.</source>
        <translation>Un autre compte utilise déjà cette adresse.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="663"/>
        <source>%1 is not in GpgFrontend&apos;s list of providers. To find its mail servers, pressing Continue asks your DNS server about %1.</source>
        <translation>%1 ne figure pas dans la liste des fournisseurs de GpgFrontend. Pour trouver ses serveurs de messagerie, appuyer sur Continuer interroge votre serveur DNS à propos de %1.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="677"/>
        <source>%1 usually refuses your normal password here. Create an app password in your %1 account settings and use that.</source>
        <translation>%1 refuse généralement votre mot de passe habituel ici. Créez un mot de passe d&apos;application dans les paramètres de votre compte %1 et utilisez-le.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="682"/>
        <source>%1 asks mail programs to sign in through its own web page, which GpgFrontend cannot do yet. Signing in works only if your account allows an app password.</source>
        <translation>%1 demande aux programmes de messagerie de se connecter via sa propre page web, ce que GpgFrontend ne peut pas encore faire. La connexion ne fonctionne que si votre compte autorise un mot de passe d&apos;application.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="767"/>
        <source>Found in DNS for %1, pointing to a server in another domain (%2). Continue only if that is your mail provider.</source>
        <translation>Trouvé dans le DNS pour %1, pointant vers un serveur d&apos;un autre domaine (%2). Ne continuez que s&apos;il s&apos;agit bien de votre fournisseur de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="776"/>
        <source>Partly found in DNS for %1, partly guessed</source>
        <translation>Partiellement trouvé dans le DNS pour %1, en partie deviné</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="779"/>
        <source>Found in DNS for %1</source>
        <translation>Trouvé dans le DNS pour %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1052"/>
        <source>%1 Added without a working connection.</source>
        <translation>%1 ajouté sans connexion fonctionnelle.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1062"/>
        <source>Not checked.</source>
        <translation>Non contrôlé.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="889"/>
        <location filename="../EMailAccountWizard.cpp" line="1038"/>
        <source>Connected</source>
        <translation>Connecté</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="790"/>
        <location filename="../EMailAccountWizard.cpp" line="1080"/>
        <source>Incoming</source>
        <translation>Entrant</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="795"/>
        <location filename="../EMailAccountWizard.cpp" line="1087"/>
        <source>Outgoing</source>
        <translation>Sortant</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="881"/>
        <source>Waiting</source>
        <translation>En attente</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="893"/>
        <source>Failed</source>
        <translation>Échec</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="901"/>
        <source>Not verified</source>
        <translation>Non vérifié</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="941"/>
        <source>Checking the servers...</source>
        <translation>Vérification des serveurs...</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="943"/>
        <source>Everything works. Continue to review the account.</source>
        <translation>Tout fonctionne. Continuez à vérifier le compte.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="947"/>
        <source>The account cannot connect yet. Correct the servers and retry, or add it anyway and fix it later in Settings.</source>
        <translation>Le compte ne peut pas encore se connecter. Corrigez les serveurs et réessayez, ou ajoutez-le quand même et corrigez la connexion plus tard dans les Paramètres.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="951"/>
        <source>The check was stopped, so nothing was verified.</source>
        <translation>La vérification a été arrêtée, donc rien n&apos;a été vérifié.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1050"/>
        <source>Could not connect. Added without a working connection.</source>
        <translation>Connexion impossible. Ajouté sans connexion fonctionnelle.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1058"/>
        <source>Not verified: the check was stopped.</source>
        <translation>Non vérifié : la vérification a été arrêtée.</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1072"/>
        <source>Name</source>
        <translation>Nom</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1074"/>
        <source>Address</source>
        <translation>Adresse</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="323"/>
        <source>Empty: send without signing in</source>
        <translation>Vide : envoyer sans se connecter</translation>
    </message>
    <message>
        <source>Server</source>
        <translation type="vanished">Serveur</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="508"/>
        <source>Retry</source>
        <translation>Réessayer</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="525"/>
        <source>Add this account anyway and fix the connection later</source>
        <translation>Ajouter ce compte quand même et corriger la connexion plus tard</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="742"/>
        <source>Entered by you</source>
        <translation>Saisi par vous</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="755"/>
        <source>Built-in settings for %1</source>
        <translation>Paramètres intégrés pour %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="772"/>
        <source>Published by %1 in DNS</source>
        <translation>Publié par %1 dans le DNS</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="774"/>
        <source>Guessed from %1</source>
        <translation>Deviné à partir de %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="798"/>
        <source>Source</source>
        <translation>Source</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="806"/>
        <source>Port %1</source>
        <translation>Port %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="885"/>
        <source>Connecting...</source>
        <translation>Connexion...</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation type="vanished">Connexion</translation>
    </message>
    <message>
        <location filename="../../../../../EMailAccountWizard.cpp" line="825"/>
        <source>I know %1 and it belongs to my mail provider</source>
        <translation>Je connais %1 et il appartient à mon fournisseur de messagerie</translation>
    </message>
</context>
<context>
    <name>EMailFolderNameDialog</name>
    <message>
        <location filename="../EMailFolderTree.cpp" line="473"/>
        <source>Rename Folder</source>
        <translation>Renommer le dossier</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="473"/>
        <source>New Folder</source>
        <translation>Nouveau dossier</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="481"/>
        <source>Rename this folder</source>
        <translation>Renommer ce dossier</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="481"/>
        <source>Create a new folder</source>
        <translation>Créer un nouveau dossier</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="488"/>
        <source>Location: %1</source>
        <translation>Emplacement : %1</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="495"/>
        <source>Folder name</source>
        <translation>Nom du dossier</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="507"/>
        <source>Name:</source>
        <translation>Nom :</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="512"/>
        <source>Rename</source>
        <translation>Renommer</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="512"/>
        <source>Create</source>
        <translation>Créer</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="552"/>
        <source>Enter a folder name.</source>
        <translation>Saisissez un nom de dossier.</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="558"/>
        <source>Enter a name different from the current one.</source>
        <translation>Saisissez un nom différent du nom actuel.</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="561"/>
        <source>A folder with this name is already there.</source>
        <translation>Un dossier portant ce nom existe déjà.</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="565"/>
        <source>Renamed on the mail server, with the folders in it.</source>
        <translation>Renommé sur le serveur de messagerie, y compris les dossiers qu&apos;il contient.</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="566"/>
        <source>The folder will be created on the mail server.</source>
        <translation>Le dossier sera créé sur le serveur de messagerie.</translation>
    </message>
</context>
<context>
    <name>EMailFolderTree</name>
    <message>
        <location filename="../EMailFolderTree.cpp" line="165"/>
        <source>Inbox</source>
        <translation>Boîte de réception</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="182"/>
        <source>Saved Searches</source>
        <translation>Recherches enregistrées</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailFolderTree.cpp" line="222"/>
        <source>%n unread</source>
        <translation>
            <numerusform>%n non lu</numerusform>
            <numerusform>%n non lus</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="299"/>
        <location filename="../EMailFolderTree.cpp" line="315"/>
        <location filename="../EMailFolderTree.cpp" line="331"/>
        <source>New Folder...</source>
        <translation>Nouveau dossier...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="305"/>
        <source>Remove Saved Search</source>
        <translation>Supprimer la recherche enregistrée</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="320"/>
        <source>Mark All as Read</source>
        <translation>Tout marquer comme lu</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="325"/>
        <source>Search This Folder</source>
        <translation>Rechercher dans ce dossier</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="335"/>
        <source>Rename...</source>
        <translation>Renommer...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="343"/>
        <source>Empty Trash...</source>
        <translation>Vider la corbeille...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="346"/>
        <source>Delete Folder...</source>
        <translation>Supprimer le dossier...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="360"/>
        <source>It holds other folders. Delete or move those first.</source>
        <translation>Il contient d&apos;autres dossiers. Supprimez-les ou déplacez-les d&apos;abord.</translation>
    </message>
</context>
<context>
    <name>EMailHeaderView</name>
    <message>
        <location filename="../EMailHeaderView.cpp" line="77"/>
        <source>Filter headers</source>
        <translation>Filtrer les en-têtes</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="79"/>
        <source>Show only the headers whose name or value contains this text.</source>
        <translation>Afficher uniquement les en-têtes dont le nom ou la valeur contient ce texte.</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="85"/>
        <source>Name</source>
        <translation>Nom</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="85"/>
        <source>Value</source>
        <translation>Valeur</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="137"/>
        <source>Copy Value</source>
        <translation>Copier la valeur</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="138"/>
        <source>Copy Whole Field</source>
        <translation>Copier tout le champ</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="179"/>
        <source>No message is open.</source>
        <translation>Aucun message n&apos;est ouvert.</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="206"/>
        <source>(malformed)</source>
        <translation>(malformé)</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="256"/>
        <source>This message has no headers to show.</source>
        <translation>Ce message n&apos;a aucun en-tête à afficher.</translation>
    </message>
</context>
<context>
    <name>EMailImapWorker</name>
    <message>
        <location filename="../EMailImapWorker.cpp" line="333"/>
        <source>The Inbox cannot be renamed or deleted.</source>
        <translation>La boîte de réception ne peut être ni renommée ni supprimée.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="338"/>
        <source>The server keeps this folder for a purpose; it cannot be renamed or deleted here.</source>
        <translation>Le serveur réserve ce dossier à un usage précis ; il ne peut être ni renommé ni supprimé ici.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="349"/>
        <source>A folder needs a name.</source>
        <translation>Un dossier doit avoir un nom.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="354"/>
        <source>A folder name cannot contain &quot;%1&quot;.</source>
        <translation>Le nom d&apos;un dossier ne peut pas contenir « %1 ».</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="360"/>
        <source>A folder name cannot contain control characters.</source>
        <translation>Le nom d&apos;un dossier ne peut pas contenir de caractères de contrôle.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="367"/>
        <source>A folder name cannot contain &quot;*&quot; or &quot;%&quot;.</source>
        <translation>Le nom d&apos;un dossier ne peut pas contenir « * » ni « % ».</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="810"/>
        <source>(This message&apos;s details could not be read)</source>
        <translation>(Les détails de ce message n&apos;ont pas pu être lus)</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2160"/>
        <source>This account has no Drafts folder.</source>
        <translation>Ce compte n&apos;a pas de dossier « Brouillons ».</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2241"/>
        <source>This server cannot move messages.</source>
        <translation>Ce serveur ne peut pas déplacer les messages.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2243"/>
        <source>The server offers neither MOVE nor UIDPLUS: moving a message would also remove the others marked for deletion.</source>
        <translation>Le serveur ne propose ni MOVE ni UIDPLUS : déplacer un message supprimerait aussi les autres messages marqués pour suppression.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2335"/>
        <source>The server did not say which version of the folder these messages were listed from.</source>
        <translation>Le serveur n&apos;a pas indiqué de quelle version du dossier ces messages ont été listés.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2346"/>
        <source>This server cannot delete single messages.</source>
        <translation>Ce serveur ne peut pas supprimer un message isolément.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2347"/>
        <source>Without UIDPLUS, a message could only be deleted together with every other message marked for deletion.</source>
        <translation>Sans UIDPLUS, un message ne pourrait être supprimé qu&apos;avec tous les autres messages marqués pour suppression.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2353"/>
        <source>Messages are deleted for good only from the Trash.</source>
        <translation>Les messages ne sont définitivement supprimés que depuis la corbeille.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2458"/>
        <location filename="../EMailImapWorker.cpp" line="2464"/>
        <source>No folder was created.</source>
        <translation>Aucun dossier n&apos;a été créé.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2465"/>
        <location filename="../EMailImapWorker.cpp" line="2519"/>
        <source>A folder with this name is already there.</source>
        <translation>Un dossier portant ce nom existe déjà.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2496"/>
        <location filename="../EMailImapWorker.cpp" line="2501"/>
        <location filename="../EMailImapWorker.cpp" line="2507"/>
        <location filename="../EMailImapWorker.cpp" line="2518"/>
        <source>The folder was not renamed.</source>
        <translation>Le dossier n&apos;a pas été renommé.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2502"/>
        <location filename="../EMailImapWorker.cpp" line="2552"/>
        <source>The server no longer lists this folder.</source>
        <translation>Le serveur ne liste plus ce dossier.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2551"/>
        <location filename="../EMailImapWorker.cpp" line="2557"/>
        <location filename="../EMailImapWorker.cpp" line="2563"/>
        <location filename="../EMailImapWorker.cpp" line="2579"/>
        <location filename="../EMailImapWorker.cpp" line="2587"/>
        <source>The folder was not deleted.</source>
        <translation>Le dossier n&apos;a pas été supprimé.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2564"/>
        <source>It holds other folders. Delete or move those first.</source>
        <translation>Il contient d&apos;autres dossiers. Supprimez-les ou déplacez-les d&apos;abord.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2580"/>
        <source>The server did not say whether the folder is empty.</source>
        <translation>Le serveur n&apos;a pas indiqué si le dossier est vide.</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailImapWorker.cpp" line="2588"/>
        <source>It still holds %Ln message(s). Move them to the Trash first.</source>
        <translation>
            <numerusform>Il contient encore %Ln message. Déplacez-le d&apos;abord dans la corbeille.</numerusform>
            <numerusform>Il contient encore %Ln messages. Déplacez-les d&apos;abord dans la corbeille.</numerusform>
        </translation>
    </message>
    <message>
        <source>It offers neither MOVE nor UIDPLUS, so a message could only be moved by removing others with it. Nothing was moved.</source>
        <translation type="vanished">Il ne propose ni MOVE ni UIDPLUS : un message ne pourrait donc être déplacé qu&apos;en supprimant d&apos;autres en même temps. Rien n&apos;a été déplacé.</translation>
    </message>
</context>
<context>
    <name>EMailMailboxSession</name>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="131"/>
        <source>Created the folder %1.</source>
        <translation>Dossier %1 créé.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="160"/>
        <source>Renamed %1 to %2.</source>
        <translation>%1 renommé en %2.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="172"/>
        <source>Deleted the folder %1.</source>
        <translation>Dossier %1 supprimé.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="203"/>
        <source>Connecting...</source>
        <translation>Connexion...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="224"/>
        <source>Connecting again...</source>
        <translation>Reconnexion...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="521"/>
        <location filename="../EMailMailboxSession.cpp" line="1143"/>
        <source>Checking for new messages...</source>
        <translation>Vérification des nouveaux messages...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="583"/>
        <source>Searching...</source>
        <translation>Recherche...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="605"/>
        <source>Searching %1 (%2 of %3)...</source>
        <translation>Recherche de %1 (%2 sur %3)...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="711"/>
        <source>Loading messages...</source>
        <translation>Chargement des messages...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="977"/>
        <location filename="../EMailMailboxSession.cpp" line="1091"/>
        <source>Loading folders...</source>
        <translation>Chargement des dossiers...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="1551"/>
        <source>Inbox</source>
        <translation>Boîte de réception</translation>
    </message>
</context>
<context>
    <name>EMailMailboxTask</name>
    <message>
        <location filename="../EMailMailboxTask.cpp" line="115"/>
        <source>The account&apos;s mailbox cannot be opened.</source>
        <translation>La boîte aux lettres du compte ne peut pas être ouverte.</translation>
    </message>
</context>
<context>
    <name>EMailMailboxView</name>
    <message>
        <location filename="../EMailMailboxView.cpp" line="433"/>
        <location filename="../EMailMailboxView.cpp" line="2551"/>
        <source>Stopped.</source>
        <translation>Arrêté.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="441"/>
        <source>The server did not take the change: %1</source>
        <translation>Le serveur n&apos;a pas pris en compte la modification : %1</translation>
    </message>
    <message numerus="yes">
        <source>Moved %n message(s) to %1.</source>
        <translation type="vanished">
            <numerusform>%n message déplacé vers %1.</numerusform>
            <numerusform>%n messages déplacés vers %1.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="453"/>
        <source>Nothing was moved: %1</source>
        <translation>Rien n&apos;a été déplacé : %1</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="596"/>
        <source>Drag one message at a time.</source>
        <translation>Faites glisser un message à la fois.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="597"/>
        <source>Wait until the message has been downloaded, then drag it.</source>
        <translation>Attendez que le message soit téléchargé, puis faites-le glisser.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="705"/>
        <source>Messages listed, and how many of them are selected or verified; the unread count is the folder&apos;s. Messages hidden by the filter are not counted.</source>
        <translation>Messages listés, et combien d&apos;entre eux sont sélectionnés ou vérifiés ; le nombre de non lus est celui du dossier. Les messages masqués par le filtre ne sont pas comptés.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="728"/>
        <source>Newer messages</source>
        <translation>Messages plus récents</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="733"/>
        <source>Older messages</source>
        <translation>Messages plus anciens</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="797"/>
        <source>Try Again</source>
        <translation>Réessayer</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="812"/>
        <source>Details</source>
        <translation>Détails</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="817"/>
        <location filename="../EMailMailboxView.cpp" line="1456"/>
        <source>Settings...</source>
        <translation>Paramètres...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="843"/>
        <source>Show the Folder List</source>
        <translation>Afficher la liste des dossiers</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="847"/>
        <source>The Mailbox is too narrow for it.</source>
        <translation>La boîte aux lettres est trop étroite pour cela.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="543"/>
        <source>The account whose mail is shown</source>
        <translation>Le compte dont le courrier est affiché</translation>
    </message>
    <message>
        <source>Words match the subject or the sender. Narrow it down with from:, to:, subject:, body:, before: and after: (YYYY-MM-DD), is:unread, is:flagged, is:signed, is:encrypted, has:attachment and larger: (such as 2M). Typing filters the messages already listed; Enter asks the server, which also searches body:.</source>
        <translation type="vanished">Les mots correspondent à l&apos;objet ou à l&apos;expéditeur. Affinez avec from:, to:, subject:, body:, before: et after: (AAAA-MM-JJ), is:unread, is:flagged, is:signed, is:encrypted, has:attachment et larger: (par exemple 2M). La saisie filtre les messages déjà listés ; Entrée interroge le serveur, qui recherche aussi dans body:.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2486"/>
        <source>This Folder</source>
        <translation>Ce dossier</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2483"/>
        <source>Search In</source>
        <translation>Rechercher dans</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1217"/>
        <location filename="../EMailMailboxView.cpp" line="2486"/>
        <source>All Folders</source>
        <translation>Tous les dossiers</translation>
    </message>
    <message>
        <source>Where Enter searches: the folder shown, or every folder of the account</source>
        <translation type="vanished">Où la touche Entrée effectue la recherche : le dossier affiché ou tous les dossiers du compte</translation>
    </message>
    <message>
        <source>Search subject or sender</source>
        <translation type="vanished">Rechercher l&apos;objet ou l&apos;expéditeur</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="908"/>
        <source>Write</source>
        <translation>Écrire</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="909"/>
        <source>Write a new message in a tab of its own</source>
        <translation>Écrire un nouveau message dans un onglet dédié</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="926"/>
        <source>View</source>
        <translation>Affichage</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2494"/>
        <source>Save This Search...</source>
        <translation>Enregistrer cette recherche...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2495"/>
        <source>Keep the search typed above among the folders.</source>
        <translation>Conserver la recherche saisie ci-dessus parmi les dossiers.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="933"/>
        <source>More</source>
        <translation>Plus</translation>
    </message>
    <message>
        <source>Check for new messages</source>
        <translation type="vanished">Rechercher de nouveaux messages</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="867"/>
        <source>Words match the subject or the sender. Narrow it down with from:, to:, subject:, body:, before: and after: (YYYY-MM-DD), is:read, is:unread, is:flagged, is:unflagged, is:signed, is:encrypted, has:attachment and larger: (such as 2M). Typing filters the messages already listed; Enter asks the server, which also searches body:. Escape clears it.</source>
        <translation>Les mots correspondent à l&apos;objet ou à l&apos;expéditeur. Affinez avec from:, to:, subject:, body:, before: et after: (AAAA-MM-JJ), is:read, is:unread, is:flagged, is:unflagged, is:signed, is:encrypted, has:attachment et larger: (par exemple 2M). La saisie filtre les messages déjà listés ; Entrée interroge le serveur, qui recherche aussi dans body:. Échap efface le filtre.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="883"/>
        <source>Show Only...</source>
        <translation>Afficher seulement...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="961"/>
        <source>Add a mail account to read your mail here.</source>
        <translation>Ajoutez un compte de messagerie pour lire votre courrier ici.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="973"/>
        <location filename="../EMailMailboxView.cpp" line="1454"/>
        <source>Add Account...</source>
        <translation>Ajouter un compte...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1011"/>
        <location filename="../EMailMailboxView.cpp" line="2731"/>
        <source>Select a message to see what it is.</source>
        <translation>Sélectionnez un message pour voir son contenu.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1207"/>
        <source>Hide the folder list</source>
        <translation>Masquer la liste des dossiers</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1227"/>
        <source>Choose a folder</source>
        <translation>Choisir un dossier</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1245"/>
        <source>Messages</source>
        <translation>Messages</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1246"/>
        <location filename="../EMailMailboxView.cpp" line="1253"/>
        <source>Fit the Width</source>
        <translation>Ajuster à la largeur</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1246"/>
        <source>Two Lines Each</source>
        <translation>Sur deux lignes</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1246"/>
        <source>Table</source>
        <translation>Tableau</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1252"/>
        <source>Message Card</source>
        <translation>Carte de message</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1253"/>
        <source>Beside the List</source>
        <translation>À côté de la liste</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1253"/>
        <source>Below the List</source>
        <translation>Sous la liste</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1261"/>
        <source>Folder List</source>
        <translation>Liste des dossiers</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1266"/>
        <source>Group Replies into Threads</source>
        <translation>Regrouper les réponses en fils de discussion</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1270"/>
        <source>Reuse One Tab for Reading</source>
        <translation>Réutiliser un onglet pour la lecture</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1277"/>
        <source>Columns</source>
        <translation>Colonnes</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1279"/>
        <source>Sort By</source>
        <translation>Trier par</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1300"/>
        <location filename="../EMailMailboxView.cpp" line="2061"/>
        <source>Date</source>
        <translation>Date</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1302"/>
        <location filename="../EMailMailboxView.cpp" line="2060"/>
        <source>Recipients</source>
        <translation>Destinataires</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1302"/>
        <location filename="../EMailMailboxView.cpp" line="2060"/>
        <source>Sender</source>
        <translation>Expéditeur</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1303"/>
        <source>Subject</source>
        <translation>Objet</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1304"/>
        <location filename="../EMailMailboxView.cpp" line="2062"/>
        <source>Size</source>
        <translation>Taille</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1305"/>
        <location filename="../EMailMailboxView.cpp" line="2063"/>
        <source>OpenPGP</source>
        <translation>OpenPGP</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1307"/>
        <source>Reverse Order</source>
        <translation>Ordre inverse</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1352"/>
        <source>Stop</source>
        <translation>Arrêter</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1356"/>
        <source>Check for New Mail (%1)</source>
        <translation>Vérifier les nouveaux messages (%1)</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1403"/>
        <source>no server is configured</source>
        <translation>aucun serveur n&apos;est configuré</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1405"/>
        <source>no username is configured</source>
        <translation>aucun nom d&apos;utilisateur n&apos;est configuré</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1407"/>
        <location filename="../EMailMailboxView.cpp" line="1511"/>
        <source>no password is stored</source>
        <translation>aucun mot de passe n&apos;est stocké</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1458"/>
        <source>Clear Cached Mail</source>
        <translation>Vider le courrier en cache</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1460"/>
        <source>Forget the folders, messages and signature checks kept for this account. They are read from the server again.</source>
        <translation>Oublier les dossiers, les messages et les vérifications de signature conservés pour ce compte. Ils seront relus depuis le serveur.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1468"/>
        <source>The cached mail of this account was cleared.</source>
        <translation>Le courrier en cache de ce compte a été vidé.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1496"/>
        <source>No account can be opened. Check Settings, under Mail Accounts.</source>
        <translation>Aucun compte ne peut être ouvert. Vérifiez Paramètres, sous Comptes de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1503"/>
        <source>This account cannot be opened: %1.</source>
        <translation>Ce compte ne peut pas être ouvert : %1.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1515"/>
        <source>No password is stored for this account. Set one in Settings, under Mail Accounts, then use Refresh.</source>
        <translation>Aucun mot de passe n&apos;est stocké pour ce compte. Définissez-en un dans Paramètres, sous Comptes de messagerie, puis utilisez Actualiser.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="853"/>
        <location filename="../EMailMailboxView.cpp" line="1534"/>
        <source>Mail Accounts</source>
        <translation>Comptes de messagerie</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="447"/>
        <source>Moved %Ln message(s) to %1.</source>
        <translation>
            <numerusform>%Ln message déplacé vers %1.</numerusform>
            <numerusform>%Ln messages déplacés vers %1.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="461"/>
        <source>Nothing was deleted: %1 changed on the server since it was listed.</source>
        <translation>Rien n&apos;a été supprimé : %1 a changé sur le serveur depuis qu&apos;il a été listé.</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="467"/>
        <source>Deleted %Ln message(s) for good.</source>
        <translation>
            <numerusform>%Ln message supprimé définitivement.</numerusform>
            <numerusform>%Ln messages supprimés définitivement.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="474"/>
        <source>Nothing was deleted: %1</source>
        <translation>Rien n&apos;a été supprimé : %1</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="492"/>
        <source>The connection was lost before the server answered. The folder list shows what the server holds once connected again.</source>
        <translation>La connexion a été perdue avant la réponse du serveur. La liste des dossiers affiche le contenu du serveur une fois la connexion rétablie.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1535"/>
        <source>The stored mail accounts could not be read by this version, so it will not change them. Use Settings, under Mail Accounts.</source>
        <translation>Les comptes de messagerie enregistrés n&apos;ont pas pu être lus par cette version, qui ne les modifiera donc pas. Utilisez Paramètres, sous Comptes de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1573"/>
        <source>%1, in all folders</source>
        <translation>%1, dans tous les dossiers</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1574"/>
        <source>%1, in %2</source>
        <translation>%1, dans %2</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1620"/>
        <source>Every message in %1 is marked read.</source>
        <translation>Tous les messages de %1 sont marqués comme lus.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1638"/>
        <source>Save Search</source>
        <translation>Enregistrer la recherche</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1640"/>
        <source>Name it. It is kept for this account, and searches all of its folders.</source>
        <translation>Nommez-la. Elle est conservée pour ce compte et recherche dans tous ses dossiers.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1642"/>
        <source>Name it. It is kept for this account, and runs in the folder it was saved in.</source>
        <translation>Nommez-la. Elle est conservée pour ce compte et s&apos;exécute dans le dossier où elle a été enregistrée.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1780"/>
        <source>Showing the newest %1 matches in all folders.</source>
        <translation>Affichage des %1 résultats les plus récents dans tous les dossiers.</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1781"/>
        <source>%n match(es) in all folders.</source>
        <translation>
            <numerusform>%n résultat dans tous les dossiers.</numerusform>
            <numerusform>%n résultats dans tous les dossiers.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1785"/>
        <source>%n match(es) on the server.</source>
        <translation>
            <numerusform>%n résultat sur le serveur.</numerusform>
            <numerusform>%n résultats sur le serveur.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1784"/>
        <source>Showing the first %1 matches.</source>
        <translation>Affichage des %1 premiers résultats.</translation>
    </message>
    <message>
        <source>Unknown sender</source>
        <translation type="vanished">Expéditeur inconnu</translation>
    </message>
    <message>
        <source>(no subject)</source>
        <translation type="vanished">(sans objet)</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1856"/>
        <source>%1-%2 of %3</source>
        <translation>%1-%2 sur %3</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1872"/>
        <source>Nothing left to read on this page.</source>
        <translation>Plus rien à lire sur cette page.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1874"/>
        <source>Nothing to decrypt on this page.</source>
        <translation>Rien à déchiffrer sur cette page.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1877"/>
        <source>No message listed matches. Press Enter to ask the server.</source>
        <translation>Aucun message listé ne correspond. Appuyez sur Entrée pour interroger le serveur.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1884"/>
        <source>Loading...</source>
        <translation>Chargement...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1889"/>
        <source>No message in any folder matches that search.</source>
        <translation>Aucun message dans aucun dossier ne correspond à cette recherche.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1891"/>
        <source>No message in this folder matches that search.</source>
        <translation>Aucun message dans ce dossier ne correspond à cette recherche.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1893"/>
        <source>This folder is empty.</source>
        <translation>Ce dossier est vide.</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1908"/>
        <source>%n message(s)</source>
        <translation>
            <numerusform>%n message</numerusform>
            <numerusform>%n messages</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1909"/>
        <source>%1 of %n message(s)</source>
        <translation>
            <numerusform>%1 sur %n message</numerusform>
            <numerusform>%1 sur %n messages</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1912"/>
        <source>%1 selected</source>
        <translation>%1 sélectionné</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1914"/>
        <source>%1 new</source>
        <translation>%1 nouveau</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1920"/>
        <source>%1 to decrypt</source>
        <translation>%1 à déchiffrer</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1932"/>
        <source>%1 unread</source>
        <translation>%1 non lu</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1935"/>
        <source>%1 verified</source>
        <translation>%1 vérifié</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2058"/>
        <source>Status</source>
        <translation>Statut</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2064"/>
        <source>Attachments</source>
        <translation>Pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2120"/>
        <source>The account this message is in is no longer set up.</source>
        <translation>Le compte auquel ce message appartient n&apos;est plus configuré.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2166"/>
        <source>The folder this message was in is no longer there.</source>
        <translation>Le dossier dans lequel se trouvait ce message n&apos;existe plus.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2177"/>
        <source>The folder was re-created on the server, so this message cannot be found by its place.</source>
        <translation>Le dossier a été recréé sur le serveur, ce message est donc introuvable à son emplacement.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2179"/>
        <source>The message is not on this page of the folder.</source>
        <translation>Le message ne se trouve pas sur cette page du dossier.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2240"/>
        <source>Wait for the last move to finish.</source>
        <translation>Attendez que le dernier déplacement soit terminé.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2268"/>
        <source>This cannot be undone.</source>
        <translation>Cette action est irréversible.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2281"/>
        <source>Delete Permanently</source>
        <translation>Supprimer définitivement</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2282"/>
        <source>Delete %Ln message(s) in %1 for good?</source>
        <translation>
            <numerusform>Supprimer définitivement %Ln message dans %1 ?</numerusform>
            <numerusform>Supprimer définitivement %Ln messages dans %1 ?</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2284"/>
        <source>Delete</source>
        <translation>Supprimer</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2293"/>
        <location filename="../EMailMailboxView.cpp" line="2338"/>
        <source>Nothing was deleted: wait for the last change to finish, and try again.</source>
        <translation>Rien n&apos;a été supprimé : attendez que la dernière modification soit terminée, puis réessayez.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2312"/>
        <source>The Trash cannot be emptied now. Wait for the last change to finish, and try again.</source>
        <translation>La corbeille ne peut pas être vidée maintenant. Attendez que la dernière modification soit terminée, puis réessayez.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2316"/>
        <source>Counting the messages in the Trash...</source>
        <translation>Comptage des messages dans la corbeille...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2322"/>
        <source>The Trash is empty.</source>
        <translation>La corbeille est vide.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2328"/>
        <location filename="../EMailMailboxView.cpp" line="2331"/>
        <source>Empty Trash</source>
        <translation>Vider la corbeille</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2329"/>
        <source>Delete the %Ln message(s) in %1 for good?</source>
        <translation>
            <numerusform>Supprimer définitivement le %Ln message dans %1 ?</numerusform>
            <numerusform>Supprimer définitivement les %Ln messages dans %1 ?</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2345"/>
        <source>The folders cannot be changed now. Wait for the last change to finish, and try again.</source>
        <translation>Les dossiers ne peuvent pas être modifiés maintenant. Attendez que la dernière modification soit terminée, puis réessayez.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2402"/>
        <location filename="../EMailMailboxView.cpp" line="2407"/>
        <source>Delete Folder</source>
        <translation>Supprimer le dossier</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2403"/>
        <source>Delete the folder %1?

Only an empty folder is deleted: the server is asked first, and a folder that still holds messages or other folders is kept.</source>
        <translation>Supprimer le dossier %1 ?

Seul un dossier vide est supprimé : le serveur est d&apos;abord interrogé, et un dossier qui contient encore des messages ou d&apos;autres dossiers est conservé.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2458"/>
        <source>Filter what is listed, or press Enter to search all folders</source>
        <translation>Filtrez la liste affichée ou appuyez sur Entrée pour rechercher dans tous les dossiers</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2459"/>
        <source>Filter this page, or press Enter to search the folder</source>
        <translation>Filtrez cette page ou appuyez sur Entrée pour rechercher dans le dossier</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2474"/>
        <source>Unread</source>
        <translation>Non lu</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2475"/>
        <source>Flagged</source>
        <translation>Suivi</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2477"/>
        <source>Encrypted to Me</source>
        <translation>Chiffré pour moi</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2478"/>
        <source>Signed</source>
        <translation>Signé</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2479"/>
        <source>Signer&apos;s Key Missing</source>
        <translation>Clé du signataire manquante</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2480"/>
        <source>Has Attachments</source>
        <translation>Contient des pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2530"/>
        <source>the password was refused</source>
        <translation>le mot de passe a été refusé</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2533"/>
        <source>the server was not found</source>
        <translation>le serveur est introuvable</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2539"/>
        <source>the secure connection was refused</source>
        <translation>la connexion sécurisée a été refusée</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2559"/>
        <source>The connection was lost. Connecting again...</source>
        <translation>La connexion a été perdue. Reconnexion...</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2630"/>
        <source>%n message(s) selected.</source>
        <translation>
            <numerusform>%n message sélectionné.</numerusform>
            <numerusform>%n messages sélectionnés.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2661"/>
        <location filename="../EMailMailboxView.cpp" line="3208"/>
        <location filename="../EMailMailboxView.cpp" line="3270"/>
        <source>This message is too large for this application to open.</source>
        <translation>Ce message est trop volumineux pour que cette application puisse l&apos;ouvrir.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2674"/>
        <source>That message came back empty.</source>
        <translation>Ce message est revenu vide.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2915"/>
        <source>None of the selected messages is signed.</source>
        <translation>Aucun des messages sélectionnés n&apos;est signé.</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2930"/>
        <source>Verifying %n message(s)...</source>
        <translation>
            <numerusform>Vérification de %n message...</numerusform>
            <numerusform>Vérification de %n messages...</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2958"/>
        <source>%n with a good signature</source>
        <translation>
            <numerusform>%n avec une bonne signature</numerusform>
            <numerusform>%n avec une bonne signature</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2959"/>
        <source>%n with a bad signature</source>
        <translation>
            <numerusform>%n avec une mauvaise signature</numerusform>
            <numerusform>%n avec une mauvaise signature</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2961"/>
        <source>%n whose signer&apos;s key is missing</source>
        <translation>
            <numerusform>%n dont la clé du signataire est absente</numerusform>
            <numerusform>%n dont la clé du signataire est absente</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2963"/>
        <source>%n with a caveat or not checked</source>
        <translation>
            <numerusform>%n avec réserve ou non vérifié</numerusform>
            <numerusform>%n avec réserve ou non vérifiés</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2965"/>
        <source>Verified %n signed message(s): %1.</source>
        <translation>
            <numerusform>%n message signé vérifié : %1.</numerusform>
            <numerusform>%n messages signés vérifiés : %1.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2989"/>
        <source>Open in Tab</source>
        <translation>Ouvrir dans un onglet</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2995"/>
        <location filename="../EMailMailboxView.cpp" line="3069"/>
        <source>Mark as Read</source>
        <translation>Marquer comme lu</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3005"/>
        <source>Next Unread</source>
        <translation>Non lu suivant</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3012"/>
        <source>Move to Trash</source>
        <translation>Déplacer vers la corbeille</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3016"/>
        <source>Archive</source>
        <translation>Archiver</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3022"/>
        <source>Delete Permanently...</source>
        <translation>Supprimer définitivement...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3040"/>
        <source>Reply</source>
        <translation>Répondre</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3042"/>
        <source>Reply All</source>
        <translation>Répondre à tous</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3046"/>
        <source>Forward</source>
        <translation>Transférer</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3049"/>
        <source>Send...</source>
        <translation>Envoyer...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3070"/>
        <source>Mark as Unread</source>
        <translation>Marquer comme non lu</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3073"/>
        <source>Unflag</source>
        <translation>Retirer le marquage</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3126"/>
        <source>Move To</source>
        <translation>Déplacer vers</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3194"/>
        <source>No other unread message on this page.</source>
        <translation>Aucun autre message non lu sur cette page.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3195"/>
        <source>No other unread message.</source>
        <translation>Aucun autre message non lu.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3297"/>
        <source>This message could not be read.</source>
        <translation>Impossible de lire ce message.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3316"/>
        <source>Decrypt it first (%1), then forward it.</source>
        <translation>Déchiffrez-le d&apos;abord (%1), puis faites-le suivre.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3331"/>
        <source>Nothing is quoted: the message is still encrypted.</source>
        <translation>Rien n&apos;est cité : le message est toujours chiffré.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3363"/>
        <source>This draft needs a sender and at least one recipient before it can be sent. Open it in a tab to finish it.</source>
        <translation>Ce brouillon nécessite un expéditeur et au moins un destinataire avant de pouvoir être envoyé. Ouvrez-le dans un onglet pour le terminer.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3367"/>
        <source>This draft could not be read.</source>
        <translation>Impossible de lire ce brouillon.</translation>
    </message>
    <message>
        <source>Remove Flag</source>
        <translation type="vanished">Retirer le suivi</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3000"/>
        <location filename="../EMailMailboxView.cpp" line="3072"/>
        <source>Flag</source>
        <translation>Marquer</translation>
    </message>
    <message>
        <source>Open</source>
        <translation type="vanished">Ouvrir</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3129"/>
        <source>Copy Subject</source>
        <translation>Copier l&apos;objet</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3131"/>
        <source>Copy Sender</source>
        <translation>Copier l&apos;expéditeur</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3133"/>
        <source>Copy Message-ID</source>
        <translation>Copier le Message-ID</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1509"/>
        <source>Password Not Saved</source>
        <translation>Mot de passe non enregistré</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1510"/>
        <source>The password for %1 could not be stored, so the account cannot sign in. Enter it again in Settings, under Mail Accounts.</source>
        <translation>Le mot de passe de %1 n&apos;a pas pu être enregistré, le compte ne peut donc pas se connecter. Saisissez-le à nouveau dans Paramètres, sous Comptes de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="460"/>
        <source>Copied, but not removed from this folder: %1</source>
        <translation>Copié, mais pas retiré de ce dossier : %1</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2333"/>
        <source>the server does not take a password</source>
        <translation>le serveur n&apos;accepte pas de mot de passe</translation>
    </message>
</context>
<context>
    <name>EMailMessageCard</name>
    <message numerus="yes">
        <location filename="../EMailMessageCard.cpp" line="191"/>
        <source>%1 and %n more</source>
        <translation>
            <numerusform>%1 et %n autre</numerusform>
            <numerusform>%1 et %n autres</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="244"/>
        <source>From</source>
        <translation>De</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="245"/>
        <source>To</source>
        <translation>À</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="246"/>
        <source>Cc</source>
        <translation>Cc</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="247"/>
        <source>Date</source>
        <translation>Date</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="248"/>
        <source>In</source>
        <translation>Dans</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="272"/>
        <location filename="../EMailMessageCard.cpp" line="636"/>
        <source>Import the Signer&apos;s Key</source>
        <translation>Importer la clé du signataire</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="275"/>
        <location filename="../EMailMessageCard.cpp" line="638"/>
        <source>Imports the key that signed this message from the copy the message carries. Only that key is imported, and nothing is looked up online.</source>
        <translation>Importe la clé qui a signé ce message à partir de la copie que le message contient. Seule cette clé est importée, aucune recherche en ligne n&apos;est effectuée.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="334"/>
        <location filename="../EMailMessageCard.cpp" line="809"/>
        <source>Verify and Decrypt are in the Operations menu.</source>
        <translation>Vérifier et Déchiffrer se trouvent dans le menu Opérations.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="391"/>
        <source>(no subject)</source>
        <translation>(sans objet)</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="392"/>
        <source>Unknown sender</source>
        <translation>Expéditeur inconnu</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="401"/>
        <source>No date</source>
        <translation>Aucune date</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMessageCard.cpp" line="411"/>
        <source>%n attachment(s)</source>
        <translation>
            <numerusform>%n pièce jointe</numerusform>
            <numerusform>%n pièces jointes</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="616"/>
        <source>%1, checking...</source>
        <translation>%1, vérification...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="631"/>
        <source>Import the Sender&apos;s Key</source>
        <translation>Importer la clé de l&apos;expéditeur</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="633"/>
        <source>Imports the key the sender&apos;s Autocrypt header carries. Nothing is looked up online.</source>
        <translation>Importe la clé portée par l&apos;en-tête Autocrypt de l&apos;expéditeur. Aucune recherche n&apos;est effectuée en ligne.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="645"/>
        <source>The message carries its sender&apos;s key, unverified: nothing in it shows the key is really theirs.</source>
        <translation>Le message contient la clé de son expéditeur, non vérifiée : rien ne prouve qu&apos;elle lui appartienne réellement.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="676"/>
        <source>Key Details</source>
        <translation>Détails de la clé</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="697"/>
        <location filename="../EMailMessageCard.cpp" line="720"/>
        <source>Unknown key</source>
        <translation>Clé inconnue</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="702"/>
        <location filename="../EMailMessageCard.cpp" line="724"/>
        <source>your key</source>
        <translation>votre clé</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="705"/>
        <source>not in your keyring, and not in the message</source>
        <translation>absente de votre trousseau de clés et du message</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="706"/>
        <location filename="../EMailMessageCard.cpp" line="726"/>
        <source>not in your keyring</source>
        <translation>absente de votre trousseau de clés</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="708"/>
        <source>Signed by %1</source>
        <translation>Signé par %1</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="718"/>
        <source>A hidden recipient</source>
        <translation>Un destinataire masqué</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="728"/>
        <source>Encrypted to %1</source>
        <translation>Chiffré pour %1</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="737"/>
        <source>You can decrypt it here.</source>
        <translation>Vous pouvez le déchiffrer ici.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="740"/>
        <source>None of these keys is yours, so it cannot be decrypted here.</source>
        <translation>Aucune de ces clés ne vous appartient, il est donc impossible de le déchiffrer ici.</translation>
    </message>
    <message>
        <source>It is open in a tab. &lt;a href=&quot;open&quot;&gt;Show it&lt;/a&gt;</source>
        <translation type="vanished">Il est ouvert dans un onglet. &lt;a href=&quot;open&quot;&gt;L&apos;afficher&lt;/a&gt;</translation>
    </message>
    <message>
        <source>Open in a tab</source>
        <translation type="vanished">Ouvrir dans un onglet</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="789"/>
        <source>Downloading the message...</source>
        <translation>Téléchargement du message...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="791"/>
        <source>Reading the message...</source>
        <translation>Lecture du message…</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="852"/>
        <source>Importing the key. The signature is checked again once it is in your keyring.</source>
        <translation>Importation de la clé. La signature sera vérifiée à nouveau une fois la clé dans votre trousseau de clés.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="829"/>
        <location filename="../EMailMessageCard.cpp" line="859"/>
        <source>The key could not be imported.</source>
        <translation>La clé n&apos;a pas pu être importée.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="754"/>
        <source>It is open in a tab. &lt;a href=&quot;open&quot;&gt;Show Tab&lt;/a&gt;</source>
        <translation>Il est ouvert dans un onglet. &lt;a href=&quot;open&quot;&gt;Afficher l&apos;onglet&lt;/a&gt;</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="756"/>
        <source>Open in Tab</source>
        <translation>Ouvrir dans un onglet</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="769"/>
        <source>Send...</source>
        <translation>Envoyer...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="771"/>
        <source>Reply</source>
        <translation>Répondre</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="772"/>
        <source>Reply All</source>
        <translation>Répondre à tous</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="773"/>
        <source>Forward</source>
        <translation>Transférer</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="804"/>
        <source>Press %1 to decrypt it (Operations menu).</source>
        <translation>Appuyez sur %1 pour le déchiffrer (menu Opérations).</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="825"/>
        <source>Importing the sender&apos;s key. It is unverified: compare its fingerprint with them before you rely on it.</source>
        <translation>Importation de la clé de l&apos;expéditeur. Elle n&apos;est pas vérifiée : comparez son empreinte avec celle de votre correspondant avant de vous y fier.</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="865"/>
        <source>The key this message carries is not the one that signed it, so nothing was imported.</source>
        <translation>La clé contenue dans ce message n&apos;est pas celle qui l&apos;a signé, rien n&apos;a donc été importé.</translation>
    </message>
</context>
<context>
    <name>EMailMessageModel</name>
    <message>
        <location filename="../EMailMessageModel.cpp" line="379"/>
        <source>To</source>
        <translation>À</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="379"/>
        <source>From</source>
        <translation>De</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="381"/>
        <source>Subject</source>
        <translation>Objet</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="383"/>
        <source>Date</source>
        <translation>Date</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="385"/>
        <source>Size</source>
        <translation>Taille</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="387"/>
        <source>OpenPGP</source>
        <translation>OpenPGP</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="389"/>
        <source>Folder</source>
        <translation>Dossier</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="397"/>
        <source>Unread, flagged, answered or open in a tab</source>
        <translation>Non lu, marqué d&apos;un drapeau, répondu ou ouvert dans un onglet</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="399"/>
        <source>Attachments</source>
        <translation>Pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="401"/>
        <source>Whether the message is signed or encrypted, and what checking it found</source>
        <translation>Indique si le message est signé ou chiffré, et ce que la vérification a révélé</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="462"/>
        <source>(no recipient)</source>
        <translation>(aucun destinataire)</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="464"/>
        <source>Unknown sender</source>
        <translation>Expéditeur inconnu</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="468"/>
        <source>(no subject)</source>
        <translation>(sans objet)</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="501"/>
        <source>Encrypted to you</source>
        <translation>Chiffré pour vous</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="503"/>
        <source>Encrypted, no key</source>
        <translation>Chiffré, aucune clé</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="505"/>
        <source>Encrypted</source>
        <translation>Chiffré</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="512"/>
        <source>Checking...</source>
        <translation>Vérification...</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="514"/>
        <source>Signer key missing</source>
        <translation>Clé du signataire manquante</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="516"/>
        <source>Verified</source>
        <translation>Vérifié</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="518"/>
        <source>Bad signature</source>
        <translation>Mauvaise signature</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="521"/>
        <source>Signed, with a caveat</source>
        <translation>Signé, avec réserve</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="524"/>
        <source>Not checked</source>
        <translation>Non vérifié</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="526"/>
        <source>Signed</source>
        <translation>Signé</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="564"/>
        <source>Unread</source>
        <translation>Non lu</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="565"/>
        <source>Flagged</source>
        <translation>Suivi</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="566"/>
        <source>Answered</source>
        <translation>Répondu</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="567"/>
        <source>Open in a tab</source>
        <translation>Ouvrir dans un onglet</translation>
    </message>
</context>
<context>
    <name>EMailMetaDataDialog</name>
    <message>
        <source>The &apos;From&apos; field cannot be empty.</source>
        <translation type="vanished">Le champ « De » ne peut pas être vide.</translation>
    </message>
    <message>
        <source>The &apos;From&apos; field must contain a valid email address.</source>
        <translation type="vanished">Le champ « De » doit contenir une adresse e-mail valide.</translation>
    </message>
    <message>
        <source>The &apos;To&apos; field cannot be empty.</source>
        <translation type="vanished">Le champ « À » ne peut pas être vide.</translation>
    </message>
    <message>
        <source>One or more &apos;To&apos; addresses are invalid. Please separate multiple addresses with &quot;;&quot;.</source>
        <translation type="vanished">Une ou plusieurs adresses « À » sont invalides. Veuillez séparer les adresses multiples par un « ; ».</translation>
    </message>
    <message>
        <source>One or more &apos;CC&apos; addresses are invalid. Please separate multiple addresses with &quot;;&quot;.</source>
        <translation type="vanished">Une ou plusieurs adresses « CC » sont invalides. Veuillez séparer les adresses multiples par un « ; ».</translation>
    </message>
    <message>
        <source>One or more &apos;BCC&apos; addresses are invalid. Please separate multiple addresses with &quot;;&quot;.</source>
        <translation type="vanished">Une ou plusieurs adresses « CCI » sont invalides. Veuillez séparer les adresses multiples par un « ; ».</translation>
    </message>
    <message>
        <source>The &apos;Subject&apos; field cannot be empty.</source>
        <translation type="vanished">Le champ « Objet » ne peut pas être vide.</translation>
    </message>
    <message>
        <source>Message</source>
        <translation type="vanished">Message</translation>
    </message>
    <message>
        <source>From</source>
        <translation type="vanished">De</translation>
    </message>
    <message>
        <source>To</source>
        <translation type="vanished">À</translation>
    </message>
    <message>
        <source>CC</source>
        <translation type="vanished">CC</translation>
    </message>
    <message>
        <source>BCC</source>
        <translation type="vanished">CCI</translation>
    </message>
    <message>
        <source>Subject</source>
        <translation type="vanished">Objet</translation>
    </message>
    <message>
        <source>Tips: You can fill in multiple email addresses, please separate them with &quot;;&quot;, except for the &apos;From&apos; field.</source>
        <translation type="vanished">Conseil : Vous pouvez saisir plusieurs adresses e-mail, veuillez les séparer par un « ; », sauf pour le champ « De ».</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation type="vanished">Annuler</translation>
    </message>
    <message>
        <source>OK</source>
        <translation type="vanished">OK</translation>
    </message>
</context>
<context>
    <name>EMailModule</name>
    <message>
        <source># EML Data Error

The provided EML data does not conform to RFC 3156 standards and cannot be processed.

**Details:** %1

### What is EML Data?
EML is a file format for representing email messages, typically including headers, body text, attachments, and metadata. Complete and properly structured EML data is required for validation.

### Suggested Solutions
1. Verify the EML data is complete and matches the structure outlined in RFC 3156.
2. Refer to the official documentation for the EML structure: %2

After correcting the EML data, try the operation again.</source>
        <translation type="vanished"># Erreur de données EML

Les données EML fournies ne sont pas conformes aux normes RFC 3156 et ne peuvent pas être traitées.

**Détails :** %1

### Qu&apos;est-ce que les données EML ?
EML est un format de fichier pour représenter des messages e-mail, comprenant généralement des en-têtes, le corps du texte, des pièces jointes et des métadonnées. Des données EML complètes et correctement structurées sont requises pour la validation.

### Solutions suggérées
1. Vérifiez que les données EML sont complètes et correspondent à la structure décrite dans la RFC 3156.
2. Consultez la documentation officielle sur la structure EML : %2

Après avoir corrigé les données EML, réessayez l&apos;opération.</translation>
    </message>
    <message>
        <source># Email Operation Error

An error occurred during the email operation. The process could not be completed.

**Details:**
- **Error Code:** %1
- **Error Message:** %2

### Possible Causes
1. The email data may be incomplete or corrupted.
2. The selected GPG key does not have the necessary permissions.
3. Issues in the GPG environment or configuration.

### Suggested Solutions
1. Ensure the email data is complete and follows the expected format.
2. Verify the GPG key has the required access permissions.
3. Check your GPG environment and configuration settings.
4. Review the error details above or application logs for further troubleshooting.

If the issue persists, consider seeking technical support or consulting the documentation.</source>
        <translation type="vanished"># Erreur d&apos;opération e-mail

Une erreur s&apos;est produite lors de l&apos;opération e-mail. Le processus n&apos;a pas pu être terminé.

**Détails :**
- **Code d&apos;erreur :** %1
- **Message d&apos;erreur :** %2

### Causes possibles
1. Les données e-mail peuvent être incomplètes ou corrompues.
2. La clé GPG sélectionnée ne dispose pas des autorisations nécessaires.
3. Problèmes dans l&apos;environnement ou la configuration GPG.

### Solutions suggérées
1. Assurez-vous que les données e-mail sont complètes et respectent le format attendu.
2. Vérifiez que la clé GPG dispose des autorisations d&apos;accès requises.
3. Vérifiez votre environnement et vos paramètres de configuration GPG.
4. Consultez les détails de l&apos;erreur ci-dessus ou les journaux de l&apos;application pour un dépannage supplémentaire.

Si le problème persiste, envisagez de contacter le support technique ou de consulter la documentation.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="106"/>
        <location filename="../EMailModule.cpp" line="222"/>
        <source>From</source>
        <translation>De</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="105"/>
        <source>E-Mail</source>
        <translation>E-mail</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="107"/>
        <location filename="../EMailModule.cpp" line="225"/>
        <source>To</source>
        <translation>À</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="108"/>
        <location filename="../EMailModule.cpp" line="228"/>
        <source>Subject</source>
        <translation>Objet</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="109"/>
        <location filename="../EMailModule.cpp" line="231"/>
        <source>CC</source>
        <translation>Cc</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="110"/>
        <location filename="../EMailModule.cpp" line="234"/>
        <source>BCC</source>
        <translation>Cci</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="111"/>
        <location filename="../EMailModule.cpp" line="237"/>
        <source>Date</source>
        <translation>Date</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="118"/>
        <source>OpenPGP</source>
        <translation>OpenPGP</translation>
    </message>
    <message>
        <source>Signed EML Data Hash (SHA1)</source>
        <translation type="vanished">Hachage des données EML signées (SHA1)</translation>
    </message>
    <message>
        <source>Message Integrity Check Algorithm</source>
        <translation type="vanished">Algorithme de contrôle d&apos;intégrité du message</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="122"/>
        <location filename="../EMailModule.cpp" line="819"/>
        <location filename="../EMailModule.cpp" line="1558"/>
        <source>Digest of Signed MIME Entity (SHA-256)</source>
        <translation>Empreinte de l&apos;entité MIME signée (SHA-256)</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="125"/>
        <location filename="../EMailModule.cpp" line="823"/>
        <location filename="../EMailModule.cpp" line="1563"/>
        <source>Declared Signature Hash (micalg)</source>
        <translation>Hachage de signature déclaré (micalg)</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1780"/>
        <source>Attachments</source>
        <translation>Pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="180"/>
        <source>Encryption Recipient</source>
        <translation>Destinataire du chiffrement</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="181"/>
        <source>Recipient</source>
        <translation>Destinataire</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="182"/>
        <source>Key ID</source>
        <translation>Identifiant de clé</translation>
    </message>
    <message>
        <source>encrypted to</source>
        <translation type="vanished">chiffré pour</translation>
    </message>
    <message>
        <source>encrypted to, not in the headers</source>
        <translation type="vanished">chiffré pour, absent des en-têtes</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1825"/>
        <source>Hidden recipient</source>
        <translation>Destinataire masqué</translation>
    </message>
    <message>
        <source>the sender withheld this key id</source>
        <translation type="vanished">l&apos;expéditeur a masqué cet identifiant de clé</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1835"/>
        <source>Recipient Check</source>
        <translation>Vérification du destinataire</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="290"/>
        <source>DETAILS</source>
        <translation>DÉTAILS</translation>
    </message>
    <message>
        <source>Decrypt</source>
        <translation type="vanished">Déchiffrer</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="292"/>
        <source>RECIPIENT</source>
        <translation>DESTINATAIRE</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">Signer</translation>
    </message>
    <message>
        <source>Verify</source>
        <translation type="vanished">Vérifier</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="294"/>
        <source>SIGNER</source>
        <translation>SIGNATAIRE</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="454"/>
        <source>Check before sending</source>
        <translation>Vérifier avant l&apos;envoi</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="455"/>
        <source>Check before exporting</source>
        <translation>Vérifier avant d&apos;exporter</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="458"/>
        <source>Something about this message is worth checking before you send it.</source>
        <translation>Quelque chose dans ce message mérite d&apos;être vérifié avant de l&apos;envoyer.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="461"/>
        <source>Something about this message is worth checking before you save it.</source>
        <translation>Quelque chose dans ce message mérite d&apos;être vérifié avant de l&apos;enregistrer.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="471"/>
        <source>Continue to Send</source>
        <translation>Continuer l&apos;envoi</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="500"/>
        <source>This message is not laid out the way an OpenPGP e-mail must be (RFC 3156), so it cannot be processed. %1</source>
        <translation>Ce message n&apos;est pas structuré comme doit l&apos;être un e-mail OpenPGP (RFC 3156), il ne peut donc pas être traité. %1</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="507"/>
        <source>The e-mail operation could not be completed. %1 (code %2)</source>
        <translation>L&apos;opération sur l&apos;e-mail n&apos;a pas pu être menée à bien. %1 (code %2)</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="683"/>
        <source> The bytes the signature covers were rewritten after it was made: their line endings are no longer CRLF. This is usually caused by a program that changed them while saving or copying the message. Checking the signature requires the original bytes.</source>
        <translation> Les octets couverts par la signature ont été réécrits après sa création : leurs fins de ligne ne sont plus en CRLF. Cela provient généralement d&apos;un programme qui les a modifiées lors de l&apos;enregistrement ou de la copie du message. La vérification de la signature nécessite les octets d&apos;origine.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="694"/>
        <source>The signature is valid, and the key that made it speaks for the address this message says it is from.</source>
        <translation>La signature est valide et la clé qui l&apos;a produite correspond à l&apos;adresse dont ce message prétend provenir.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="700"/>
        <source>The signatures that were checked are valid, but this message also carries parts no signature covers. Those parts could have been added or changed by anyone in the path, and the text shown may be one of them. See the Security tab for which parts are signed.</source>
        <translation>Les signatures qui ont été vérifiées sont valides, mais ce message comporte aussi des parties qu&apos;aucune signature ne couvre. Ces parties ont pu être ajoutées ou modifiées par n&apos;importe qui en cours de route, et le texte affiché peut en faire partie. Consultez l&apos;onglet Sécurité pour savoir quelles parties sont signées.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="708"/>
        <source>The signature itself is valid, but the key that made it does not speak for the address this message says it is from. That is what a signature moved from another message looks like, so it is worth checking who the signer is before trusting the contents.</source>
        <translation>La signature elle-même est valide, mais la clé qui l&apos;a produite ne correspond pas à l&apos;adresse dont ce message prétend provenir. C&apos;est ce à quoi ressemble une signature déplacée depuis un autre message, il est donc utile de vérifier qui est le signataire avant de se fier au contenu.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="716"/>
        <source>The key that made this signature is not in your keyring, so nothing here can say whether the signature is genuine. Import the sender&apos;s key and verify again.</source>
        <translation>La clé qui a produit cette signature n&apos;est pas dans votre trousseau de clés ; rien ne permet donc de dire si la signature est authentique. Importez la clé de l&apos;expéditeur et vérifiez à nouveau.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="723"/>
        <source>The signature was made with a key that has expired, or the signature itself has. It may still be genuine; what cannot be confirmed is that the key was valid at the time it was used.</source>
        <translation>La signature a été apposée avec une clé qui a expiré, ou la signature elle-même a expiré. Elle peut être authentique malgré tout ; ce qui ne peut pas être confirmé, c&apos;est que la clé était valide au moment où elle a été utilisée.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="730"/>
        <source>The signature does not match the bytes it covers. Either the message was changed after it was signed, or the signature was not made for this message.</source>
        <translation>La signature ne correspond pas aux octets qu&apos;elle couvre. Soit le message a été modifié après avoir été signé, soit la signature n&apos;a pas été créée pour ce message.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="738"/>
        <source>The signature matches the bytes it covers, but it was made with a key the sender&apos;s certificate does not authorize to sign. It cannot be relied on as the sender&apos;s signature.</source>
        <translation>La signature correspond aux octets qu&apos;elle couvre, mais elle a été faite avec une clé que le certificat de l&apos;expéditeur n&apos;autorise pas à signer. On ne peut pas s&apos;y fier comme signature de l&apos;expéditeur.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="746"/>
        <source>The check could not be completed, so nothing is known about this signature either way. This is not a statement that the signature is bad.</source>
        <translation>La vérification n&apos;a pas pu être menée à bien, on ne sait donc rien de cette signature, dans un sens comme dans l&apos;autre. Cela ne signifie pas que la signature est invalide.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="754"/>
        <source>This message claims to carry an OpenPGP signature, but its structure does not hold up well enough to check one.</source>
        <translation>Ce message prétend avoir été signé avec une signature OpenPGP, mais sa structure ne se prête pas assez à la vérification d&apos;une telle signature.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="760"/>
        <source>The signatures in this message cover the encrypted data rather than the content you read. They confirm who encrypted the message, but say nothing about who wrote what is inside it.</source>
        <translation>Les signatures de ce message couvrent les données chiffrées plutôt que le contenu que vous lisez. Elles confirment qui a chiffré le message, mais elle ne disent rien sur qui a écrit ce qui se trouve à l&apos;intérieur.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="768"/>
        <source>Not every signed part of this message was checked, so it cannot be called verified. A message with this many signatures is unusual.</source>
        <translation>Les parties signées de ce message n&apos;ont pas toutes été vérifiées, il ne peut donc pas être considéré comme vérifié. Un message comportant autant de signatures est inhabituel.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="779"/>
        <source>There was no signature in this message to check.</source>
        <translation>Ce message ne contenait aucune signature à vérifier.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="831"/>
        <location filename="../EMailModule.cpp" line="1572"/>
        <source>**Note**: the signed part is not in canonical form, because its line endings are not CRLF. Something rewrote this message after it was signed, which is usually a program that changed line endings while saving or copying it. A signature cannot verify against these bytes, and importing the sender&apos;s key will not change that.</source>
        <translation>**Remarque** : la partie signée n&apos;est pas sous forme canonique, car ses fins de ligne ne sont pas au format CRLF. Quelque chose a réécrit ce message après sa signature, généralement un programme qui a modifié les fins de ligne lors de l&apos;enregistrement ou de la copie. Une signature ne peut pas être vérifiée à partir de ces octets, et importer la clé de l&apos;expéditeur n&apos;y changera rien.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="847"/>
        <source>Verify E-Mail</source>
        <translation>Vérifier l&apos;e-mail</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1767"/>
        <source>, an OpenPGP key</source>
        <translation>, une clé OpenPGP</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1770"/>
        <source>, not covered by the signature</source>
        <translation>, non couvert par la signature</translation>
    </message>
    <message>
        <source>in %1, but not encrypted to it: cannot read</source>
        <translation type="vanished">dans %1, mais pas chiffré pour elle : impossible à lire</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="891"/>
        <location filename="../EMailModule.cpp" line="938"/>
        <source>Decrypt E-Mail</source>
        <translation>Déchiffrer l&apos;e-mail</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="987"/>
        <location filename="../EMailModule.cpp" line="1028"/>
        <location filename="../EMailModule.cpp" line="1075"/>
        <location filename="../EMailModule.cpp" line="1100"/>
        <source>Sign E-Mail</source>
        <translation>Signer l&apos;e-mail</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1137"/>
        <location filename="../EMailModule.cpp" line="1185"/>
        <location filename="../EMailModule.cpp" line="1228"/>
        <location filename="../EMailModule.cpp" line="1253"/>
        <source>Encrypt E-Mail</source>
        <translation>Chiffrer l&apos;e-mail</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1378"/>
        <location filename="../EMailModule.cpp" line="1407"/>
        <source>Encrypt and Sign E-Mail</source>
        <translation>Chiffrer et signer l&apos;e-mail</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1473"/>
        <source>This message is not signed, so there is no signature to check. It was decrypted successfully.</source>
        <translation>Ce message n&apos;est pas signé, il n&apos;y a donc aucune signature à vérifier. Il a été déchiffré avec succès.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1477"/>
        <source>The decrypted content is not a MIME message, so there is no signature to check. It was decrypted successfully.</source>
        <translation>Le contenu déchiffré n&apos;est pas un message MIME, il n&apos;y a donc aucune signature à vérifier. Il a été déchiffré avec succès.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1545"/>
        <source>This message was decrypted. It carries no signature, so nothing here says who sent it.</source>
        <translation>Ce message a été déchiffré. Il ne porte aucune signature, donc rien n&apos;indique qui l&apos;a envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1551"/>
        <source>The signature was made inside the encryption and covers the whole message.</source>
        <translation>La signature a été apposée à l&apos;intérieur du chiffrement et couvre l&apos;ensemble du message.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1596"/>
        <source>Decrypt and Verify E-Mail</source>
        <translation>Déchiffrer et vérifier l&apos;e-mail</translation>
    </message>
    <message>
        <source>Save file</source>
        <translation type="vanished">Enregistrer le fichier</translation>
    </message>
    <message>
        <source>E-Mail Message (*.eml);;All Files (*)</source>
        <translation type="vanished">Message e-mail (*.eml);;Tous les fichiers (*)</translation>
    </message>
    <message>
        <source>Warning</source>
        <translation type="vanished">Avertissement</translation>
    </message>
    <message>
        <source>in %1, but not encrypted to it: they cannot read this message</source>
        <translation type="vanished">dans %1, mais non chiffré pour les destinataires : ils ne pourront pas lire ce message</translation>
    </message>
    <message>
        <source>encrypted to, but not listed in the headers</source>
        <translation type="vanished">chiffré pour, mais non listé dans les en-têtes</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1826"/>
        <source>the sender withheld this key ID</source>
        <translation>l&apos;expéditeur a retenu cet identifiant de clé</translation>
    </message>
    <message>
        <source>Cannot write file %1:
%2.</source>
        <translation type="vanished">Impossible d&apos;écrire le fichier %1 :
%2.</translation>
    </message>
    <message>
        <source>%1 is not an ordinary file, so it cannot be opened as a message.</source>
        <translation type="vanished">%1 n&apos;est pas un fichier ordinaire, il ne peut donc pas être ouvert en tant que message.</translation>
    </message>
    <message>
        <source>The file %1 is too large (%2) to be opened. The maximum allowed size is %3.</source>
        <translation type="vanished">Le fichier %1 est trop volumineux (%2) pour être ouvert. La taille maximale autorisée est de %3.</translation>
    </message>
    <message>
        <source>Cannot read file%1:
%2.</source>
        <translation type="vanished">Impossible de lire le fichier%1 :
%2.</translation>
    </message>
    <message>
        <source>The file %1 is too large (%2 bytes) to be opened. The maximum allowed size is 1 MB.</source>
        <translation type="vanished">Le fichier %1 est trop volumineux (%2 octets) pour être ouvert. La taille maximale autorisée est de 1 Mo.</translation>
    </message>
    <message>
        <source>Cannot read file %1:
%2.</source>
        <translation type="vanished">Impossible de lire le fichier %1 :
%2.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1774"/>
        <source>File</source>
        <translation>Fichier</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1793"/>
        <source>Encrypted to</source>
        <translation>Chiffré pour</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1806"/>
        <source>Not encrypted to</source>
        <translation>Non chiffré pour</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1808"/>
        <source>in %1: they cannot read this message</source>
        <translation>dans %1 : ils ne peuvent pas lire ce message</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1817"/>
        <source>not listed in the headers</source>
        <translation>non listé dans les en-têtes</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1555"/>
        <source>This message was decrypted, but its signature could not be checked, so nothing here says who sent it.</source>
        <translation>Ce message a été déchiffré, mais sa signature n&apos;a pas pu être vérifiée : rien ici n&apos;indique qui l&apos;a envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="233"/>
        <source>Address</source>
        <translation>Adresse</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="239"/>
        <source>Also encrypted to your key</source>
        <translation>Également chiffré pour votre clé</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="247"/>
        <source>key not usable: %1</source>
        <translation>clé inutilisable : %1</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="249"/>
        <source>no key of yours for it can encrypt here</source>
        <translation>aucune de vos clés ne peut chiffrer ici</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="252"/>
        <source>Not encrypted to your own key</source>
        <translation>Non chiffré pour votre propre clé</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="255"/>
        <source>Reason</source>
        <translation>Raison</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="280"/>
        <source>Signing Key</source>
        <translation>Clé de signature</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="281"/>
        <source>It has no user ID for the From address %1</source>
        <translation>Il n&apos;a aucun ID utilisateur pour l&apos;adresse d&apos;expédition %1</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="286"/>
        <source>Cannot Read It</source>
        <translation>Impossible de le lire</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="298"/>
        <source>Not in To or Cc</source>
        <translation>Absent des champs À et Cc</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="301"/>
        <source>Note</source>
        <translation>Remarque</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="302"/>
        <source>Every reader can see the key IDs a message is encrypted to.</source>
        <translation>Tout lecteur peut voir les identifiants des clés pour lesquelles un message est chiffré.</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="306"/>
        <source>Worth Checking</source>
        <translation>À vérifier</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="481"/>
        <source>not in this key database</source>
        <translation>absente de cette base de données de clés</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="484"/>
        <source>expired</source>
        <translation>expirée</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="486"/>
        <source>revoked</source>
        <translation>révoquée</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="488"/>
        <source>disabled</source>
        <translation>désactivée</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="490"/>
        <source>cannot sign</source>
        <translation>impossible de signer</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="492"/>
        <source>no secret key</source>
        <translation>aucune clé secrète</translation>
    </message>
</context>
<context>
    <name>EMailPageView</name>
    <message>
        <location filename="../EMailPageView.cpp" line="3858"/>
        <source>Draft saved at %1</source>
        <translation>Brouillon enregistré à %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3871"/>
        <source>Draft</source>
        <translation>Brouillon</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3876"/>
        <source>Reply to a message here</source>
        <translation>Réponse à un message d’ici</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3880"/>
        <source>Decrypted</source>
        <translation>Déchiffré</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3899"/>
        <source>Mailbox</source>
        <translation>Boîte aux lettres</translation>
    </message>
    <message>
        <source>separate several addresses with &quot;;&quot;</source>
        <translation type="vanished">séparez plusieurs adresses par &quot;;&quot;</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="631"/>
        <source>From:</source>
        <translation>De :</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="644"/>
        <source>Cc/Bcc</source>
        <translation>Cc/Cci</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="665"/>
        <source>To:</source>
        <translation>À :</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="666"/>
        <source>Cc:</source>
        <translation>Cc :</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="667"/>
        <source>Bcc:</source>
        <translation>Cci :</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="678"/>
        <source>Subject:</source>
        <translation>Objet :</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="751"/>
        <source>Send...</source>
        <translation>Envoyer...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="752"/>
        <source>Send this message through a configured mail account.</source>
        <translation>Envoyer ce message via un compte de messagerie configuré.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="777"/>
        <source>Save Draft to Mailbox</source>
        <translation>Enregistrer le brouillon dans la boîte aux lettres</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="778"/>
        <source>Keep the message as it is now in the Drafts folder of a mail account, in place of the copy saved there before. The server stores what the message holds: encrypt it first to keep it unreadable there.</source>
        <translation>Conservez le message tel qu&apos;il est actuellement dans le dossier Brouillons d&apos;un compte de messagerie, à la place de la copie qui y a été enregistrée auparavant. Le serveur stocke ce que contient le message : chiffrez-le d&apos;abord pour qu&apos;il y reste illisible.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="900"/>
        <location filename="../EMailPageView.cpp" line="1362"/>
        <source>Write your message here.</source>
        <translation>Écrivez votre message ici.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="759"/>
        <source>Add one or more files to this message. Files can also be dropped onto the message.</source>
        <translation>Ajoutez un ou plusieurs fichiers à ce message. Vous pouvez également déposer des fichiers sur le message.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1034"/>
        <source>Take the selected attachments out of this message.</source>
        <translation>Retirez les pièces jointes sélectionnées de ce message.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1022"/>
        <source>Write the selected attachments to a folder.</source>
        <translation>Enregistrer les pièces jointes sélectionnées dans un dossier.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1025"/>
        <source>Write every attachment to a folder.</source>
        <translation>Enregistrer toutes les pièces jointes dans un dossier.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1266"/>
        <source>This message is encrypted. Decrypt it before editing it.</source>
        <translation>Ce message est chiffré. Déchiffrez-le avant de le modifier.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1270"/>
        <source>This message is encrypted and signed. Decrypt it, then remove the signature, before editing it.</source>
        <translation>Ce message est chiffré et signé. Déchiffrez-le, puis supprimez la signature, avant de le modifier.</translation>
    </message>
    <message>
        <source>Raw Source</source>
        <translation type="vanished">Source brute</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="604"/>
        <source>Separate several addresses with &quot;;&quot;</source>
        <translation>Séparez plusieurs adresses par &quot;;&quot;</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="817"/>
        <location filename="../EMailPageView.cpp" line="982"/>
        <source>Attachments</source>
        <translation>Pièces jointes</translation>
    </message>
    <message>
        <source>More attachment actions</source>
        <translation type="vanished">Autres actions sur les pièces jointes</translation>
    </message>
    <message>
        <source>Protected Message</source>
        <translation type="vanished">Message protégé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4102"/>
        <source>These bytes are covered by a signature, or are ciphertext. Remove the signature, or decrypt the message, before editing its source.</source>
        <translation>Ces octets sont couverts par une signature, ou sont du texte chiffré. Supprimez la signature, ou déchiffrez le message, avant de modifier sa source.</translation>
    </message>
    <message>
        <source>Stop Editing</source>
        <translation type="vanished">Arrêter la modification</translation>
    </message>
    <message>
        <source>Edit Raw Source</source>
        <translation type="vanished">Modifier la source brute</translation>
    </message>
    <message>
        <source>You are editing the raw message source. What you type here is the document.</source>
        <translation type="vanished">Vous modifiez la source brute du message. Ce que vous tapez ici est le document.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4099"/>
        <source>This message is locked for inspection. Its source cannot be edited.</source>
        <translation>Ce message est verrouillé pour inspection. Sa source ne peut pas être modifiée.</translation>
    </message>
    <message>
        <source>Read-only. Unlock to edit the message source directly.</source>
        <translation type="vanished">Lecture seule. Déverrouillez pour modifier directement la source du message.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1798"/>
        <source>untitled.eml</source>
        <translation>Sans titre.eml</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1832"/>
        <location filename="../EMailPageView.cpp" line="1881"/>
        <source>This message is encrypted</source>
        <translation>Ce message est chiffré</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1860"/>
        <location filename="../EMailPageView.cpp" line="2747"/>
        <location filename="../EMailPageView.cpp" line="2758"/>
        <source>Decrypt</source>
        <translation>Déchiffrer</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1880"/>
        <source>This message is encrypted and signed</source>
        <translation>Ce message est chiffré et signé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1904"/>
        <source>The recipients are not named in the headers.</source>
        <translation>Les destinataires ne sont pas nommés dans les en-têtes.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1905"/>
        <source>Addressed to %1</source>
        <translation>Adressé à %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1972"/>
        <source>You hold the private key for %1, so this message can be opened here.</source>
        <translation>Vous détenez la clé privée pour %1, ce message peut donc être ouvert ici.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1975"/>
        <source>You hold private keys for %1, so this message can be opened here.</source>
        <translation>Vous détenez des clés privées pour %1, ce message peut donc être ouvert ici.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1984"/>
        <source>This message is encrypted to keys you do not hold the private half of, so it cannot be opened on this computer.</source>
        <translation>Ce message est chiffré pour des clés dont vous ne détenez pas la partie privée, il ne peut donc pas être ouvert sur cet ordinateur.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1992"/>
        <source>Some recipients of this message were deliberately not named, so there is no way to tell whether you can open it until you try.</source>
        <translation>Certains destinataires de ce message sont volontairement anonymes, il est donc impossible de savoir si vous pouvez l&apos;ouvrir avant d&apos;essayer.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1995"/>
        <source>The recipients of this message cannot be read, so there is no way to tell whether you can open it until you try.</source>
        <translation>Les destinataires de ce message ne peuvent pas être lus, il est donc impossible de savoir si vous pouvez l&apos;ouvrir avant d&apos;essayer.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2033"/>
        <source>The recipients are not named, so there is no way to tell whether you can open this until you try.</source>
        <translation>Les destinataires ne sont pas nommés, il est donc impossible de savoir si vous pouvez l&apos;ouvrir avant d&apos;essayer.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2067"/>
        <source>attach a public key</source>
        <translation>joindre une clé publique</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2088"/>
        <source>add text to this message</source>
        <translation>ajouter du texte à ce message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2105"/>
        <source>Message Locked</source>
        <translation>Message verrouillé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2106"/>
        <source>This message is open for inspection only, so it is not possible to %1.</source>
        <translation>Ce message est ouvert en lecture seule ; il n&apos;est donc pas possible de %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2115"/>
        <source>Message Is Encrypted</source>
        <translation>Message chiffré</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2116"/>
        <source>Decrypt this message before trying to %1.</source>
        <translation>Déchiffrez ce message avant d’essayer de %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2124"/>
        <source>Message Is Signed</source>
        <translation>Message signé</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailPageView.cpp" line="3801"/>
        <source>Saved %n file(s).</source>
        <translation>
            <numerusform>%n fichier enregistré.</numerusform>
            <numerusform>%n fichiers enregistrés.</numerusform>
        </translation>
    </message>
    <message>
        <source>In %1</source>
        <translation type="vanished">Dans %1</translation>
    </message>
    <message>
        <source>Draft saved in %1 at %2</source>
        <translation type="vanished">Brouillon enregistré dans %1 à %2</translation>
    </message>
    <message>
        <source>Draft in %1</source>
        <translation type="vanished">Brouillon dans %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3869"/>
        <source>Show in Mailbox</source>
        <translation>Afficher dans la boîte aux lettres</translation>
    </message>
    <message>
        <source>Reply to a message in %1</source>
        <translation type="vanished">Répondre à un message dans %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3875"/>
        <source>Show the Original</source>
        <translation>Afficher l&apos;original</translation>
    </message>
    <message>
        <source>Decrypted from %1</source>
        <translation type="vanished">Déchiffré depuis %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3888"/>
        <source>%1 · %2</source>
        <comment>where the draft is, then what became of the earlier copy</comment>
        <translation>%1 · %2</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3912"/>
        <source>Keep Open</source>
        <translation>Garder ouvert</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3964"/>
        <location filename="../EMailPageView.cpp" line="3973"/>
        <location filename="../EMailPageView.cpp" line="3993"/>
        <source>Draft Not Saved</source>
        <translation>Brouillon non enregistré</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3965"/>
        <source>No password is stored for %1. Set one in Settings, under Mail Accounts.</source>
        <translation>Aucun mot de passe n&apos;est enregistré pour %1. Définissez-en un dans Paramètres, sous Comptes de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3974"/>
        <source>The message could not be assembled.</source>
        <translation>Le message n&apos;a pas pu être assemblé.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4013"/>
        <source>the earlier copy is marked deleted</source>
        <translation>la copie précédente est marquée comme supprimée</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4015"/>
        <source>the earlier copy was kept</source>
        <translation>la copie précédente a été conservée</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4074"/>
        <source>Cannot Save</source>
        <translation>Enregistrement impossible</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4075"/>
        <source>This message could not be assembled from what is in the window, most often because an attachment could not be encoded. Saving now would write an older version of it, so nothing was saved. Your changes are still here.</source>
        <translation>Ce message n&apos;a pas pu être assemblé à partir du contenu de la fenêtre, le plus souvent parce qu&apos;une pièce jointe n&apos;a pas pu être encodée. Enregistrer maintenant écrirait une version plus ancienne du message ; rien n&apos;a donc été enregistré. Vos modifications sont toujours là.</translation>
    </message>
    <message>
        <source>This is a draft you are still writing, not a message that was received, so there is nothing here to act on yet.</source>
        <translation type="vanished">Ceci est un brouillon que vous rédigez encore, pas un message reçu, donc il n&apos;y a rien à traiter pour l&apos;instant.</translation>
    </message>
    <message>
        <source>This message cannot be edited anyway: it is signed or encrypted, so it is already protected from being rewritten.</source>
        <translation type="vanished">Ce message ne peut de toute façon pas être modifié : il est signé ou chiffré, il est donc déjà protégé contre toute réécriture.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2474"/>
        <source>No mail account is set up yet. Add one in Settings, under Mail Accounts, and this message can be sent.</source>
        <translation>Aucun compte de messagerie n&apos;est configuré pour le moment. Ajoutez-en un dans Paramètres, sous Comptes de messagerie, et ce message pourra être envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2477"/>
        <source>Fill in who this message is from.</source>
        <translation>Indiquez qui est l&apos;expéditeur de ce message.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2479"/>
        <source>The From address does not look like an e-mail address.</source>
        <translation>L&apos;adresse « De » ne ressemble pas à une adresse e-mail.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2481"/>
        <source>Add at least one recipient.</source>
        <translation>Ajoutez au moins un destinataire.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2483"/>
        <source>Give this message a subject.</source>
        <translation>Donnez un objet à ce message.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2492"/>
        <source>This does not look like an e-mail address: %1</source>
        <translation>Ceci ne ressemble pas à une adresse e-mail : %1</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="124"/>
        <source>Encrypted</source>
        <translation>Chiffré</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="162"/>
        <source>Signing key not authorized</source>
        <translation>Clé de signature non autorisée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="169"/>
        <source>Signature could not be checked</source>
        <translation>La signature n&apos;a pas pu être vérifiée.</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="173"/>
        <source>Malformed OpenPGP structure</source>
        <translation>Structure OpenPGP malformée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="183"/>
        <source>Not signed or encrypted</source>
        <translation>Ni signé ni chiffré</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2712"/>
        <source>This message is locked for inspection.</source>
        <translation>Ce message est verrouillé pour inspection.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2727"/>
        <source>Sign...</source>
        <translation>Signer...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2728"/>
        <source>Encrypt...</source>
        <translation>Chiffrer...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2729"/>
        <source>Encrypt and Sign...</source>
        <translation>Chiffrer et signer...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2733"/>
        <source>Verify Signature</source>
        <translation>Vérifier la signature</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2734"/>
        <source>Signature Details...</source>
        <translation>Détails de la signature...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2738"/>
        <source>Sign Again With Another Key...</source>
        <translation>Signer à nouveau avec une autre clé...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2739"/>
        <location filename="../EMailPageView.cpp" line="2764"/>
        <source>Remove Signature...</source>
        <translation>Supprimer la signature...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2748"/>
        <location filename="../EMailPageView.cpp" line="2757"/>
        <source>Decrypt and Verify</source>
        <translation>Déchiffrer et vérifier</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2750"/>
        <source>Encryption Details...</source>
        <translation>Détails du chiffrement...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="766"/>
        <location filename="../EMailPageView.cpp" line="2760"/>
        <source>Details...</source>
        <translation>Détails...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="610"/>
        <source>%1.

Blind recipients are never written into the message: a Bcc header would tell every recipient who was blind-copied. They are not saved with the file, and they do not choose encryption keys.

An encrypted message lists the key ID of every key it was encrypted to, where every recipient can read it. Encrypting to a blind recipient&apos;s key therefore reveals that they received it.</source>
        <translation>%1.

Les destinataires en copie cachée ne sont jamais écrits dans le message : un en-tête Cci révélerait à chaque destinataire qui a été mis en copie cachée. Ils ne sont pas enregistrés avec le fichier et ils n&apos;interviennent pas dans le choix des clés de chiffrement.

Un message chiffré énumère l&apos;identifiant de clé de chaque clé avec laquelle il a été chiffré, là où chaque destinataire peut le lire. Chiffrer avec la clé d&apos;un destinataire en copie cachée révèle donc qu&apos;il l&apos;a reçu.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2265"/>
        <source>Restart to Show Preview</source>
        <translation>Redémarrer pour afficher l&apos;aperçu</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2267"/>
        <source>The message preview was just installed. Restart GpgFrontend to use it.</source>
        <translation>L&apos;aperçu des messages vient d&apos;être installé. Redémarrez GpgFrontend pour l&apos;utiliser.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2272"/>
        <source>Show Preview</source>
        <translation>Afficher l&apos;aperçu</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2774"/>
        <source>Decrypt this message first.</source>
        <translation>Déchiffrez d&apos;abord ce message.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2783"/>
        <source>What Is Wrong With This Message?</source>
        <translation>Qu&apos;est-ce qui ne va pas avec ce message ?</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2787"/>
        <source>Try to Verify Anyway</source>
        <translation>Essayer de vérifier quand même</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2788"/>
        <source>Try to Decrypt Anyway</source>
        <translation>Essayer de déchiffrer quand même</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2803"/>
        <source>Signature Not Reachable</source>
        <translation>Signature inaccessible</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2804"/>
        <source>The signature is inside the encrypted part of this message. Decrypt it first.</source>
        <translation>La signature se trouve dans la partie chiffrée de ce message. Déchiffrez-le d&apos;abord.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2808"/>
        <source>Nothing to Remove</source>
        <translation>Rien à supprimer</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2809"/>
        <source>This message carries no signature.</source>
        <translation>Ce message ne comporte aucune signature.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2813"/>
        <source>Cannot Remove the Signature</source>
        <translation>Impossible de supprimer la signature</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2814"/>
        <source>This message does not follow RFC 3156 closely enough to take its signature off safely. Edit the raw source instead.</source>
        <translation>Ce message ne respecte pas assez la RFC 3156 pour que sa signature puisse être retirée en toute sécurité. Modifiez plutôt la source brute.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2822"/>
        <source>Remove Signature</source>
        <translation>Supprimer la signature</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2823"/>
        <source>Remove the signature from this message?

The signature is discarded and the message becomes an ordinary, unsigned one. The message itself is kept exactly as it is. This cannot be undone.</source>
        <translation>Supprimer la signature de ce message ?

La signature est abandonnée et le message devient un message ordinaire non signé. Le message lui-même est conservé tel quel. Cette action est irréversible.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2943"/>
        <source>signed</source>
        <translation>signé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2969"/>
        <source>unsigned</source>
        <translation>non signé</translation>
    </message>
    <message>
        <source>Cannot send</source>
        <translation type="vanished">Impossible d&apos;envoyer</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3214"/>
        <source>This message needs a sender and at least one recipient before it can be sent.</source>
        <translation>Ce message nécessite un expéditeur et au moins un destinataire avant de pouvoir être envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Type</source>
        <translation>Type</translation>
    </message>
    <message>
        <source>Message</source>
        <translation type="vanished">Message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="470"/>
        <source>Structure</source>
        <translation>Structure</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="469"/>
        <source>Security</source>
        <translation>Sécurité</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="450"/>
        <source>Message Details</source>
        <translation>Détails du message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="471"/>
        <source>Headers</source>
        <translation>En-têtes</translation>
    </message>
    <message>
        <source>%1.

Blind recipients are never written into the message: a Bcc header would tell every recipient who was blind-copied. They are used to choose encryption recipients and are not saved with the file.</source>
        <translation type="vanished">%1.

Les destinataires en Cci ne sont jamais écrits dans le message : un en-tête Cci révélerait à chaque destinataire l&apos;identité des destinataires en Cci. Ils servent à sélectionner les destinataires du chiffrement et ne sont pas enregistrés avec le fichier.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="649"/>
        <source>Show carbon copy and blind carbon copy (%1)</source>
        <translation>Afficher les champs Cc et Cci (%1)</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="720"/>
        <source>%1 (%2)</source>
        <translation>%1 (%2)</translation>
    </message>
    <message>
        <source>Show the message</source>
        <translation type="vanished">Afficher le message</translation>
    </message>
    <message>
        <source>Show the raw document</source>
        <translation type="vanished">Afficher le document brut</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="740"/>
        <source>Reply</source>
        <translation>Répondre</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="741"/>
        <source>Write a reply to the sender.</source>
        <translation>Rédiger une réponse à l&apos;expéditeur.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="744"/>
        <source>Reply All</source>
        <translation>Répondre à tous</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="745"/>
        <source>Write a reply to the sender and everyone else who was addressed. Blind recipients are not included.</source>
        <translation>Rédiger une réponse à l&apos;expéditeur et à tous les autres destinataires. Les destinataires en copie cachée ne sont pas inclus.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="748"/>
        <source>Forward</source>
        <translation>Transférer</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="749"/>
        <source>Pass this message on, with its attachments.</source>
        <translation>Transmettre ce message avec ses pièces jointes.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="771"/>
        <location filename="../EMailPageView.cpp" line="852"/>
        <source>Read-only</source>
        <translation>Lecture seule</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="772"/>
        <source>Lock this message so it cannot be edited or rewritten. Reply and Forward still work and produce new messages.</source>
        <translation>Verrouiller ce message afin qu&apos;il ne puisse pas être modifié ou réécrit. Répondre et Transférer fonctionnent toujours et produisent de nouveaux messages.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="767"/>
        <source>Show what is known about this message: its signatures, its structure and its headers.</source>
        <translation>Afficher ce que l&apos;on sait de ce message : ses signatures, sa structure et ses en-têtes.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Size</source>
        <translation>Taille</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Signed</source>
        <translation>Signé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Name</source>
        <translation>Nom</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="758"/>
        <source>Attach File...</source>
        <translation>Joindre un fichier...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1032"/>
        <location filename="../EMailPageView.cpp" line="3521"/>
        <source>Remove</source>
        <translation>Supprimer</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1020"/>
        <location filename="../EMailPageView.cpp" line="3508"/>
        <source>Save...</source>
        <translation>Enregistrer...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1024"/>
        <source>Save All...</source>
        <translation>Tout enregistrer...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1257"/>
        <source>This message is open for inspection only. It cannot be edited or rewritten; Reply and Forward still work, and produce new messages.</source>
        <translation>Ce message est ouvert pour simple inspection. Il ne peut être ni modifié ni réécrit ; Répondre et Transférer restent disponibles et produisent de nouveaux messages.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1277"/>
        <source>This message is signed. Remove the signature before editing it. An edit under a signature reads as a forgery.</source>
        <translation>Ce message est signé. Supprimez la signature avant de le modifier. Une modification sous une signature est perçue comme une falsification.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1300"/>
        <source>This message was written in HTML. It is shown as its source rather than rendered: nothing here loads images or follows links.</source>
        <translation>Ce message a été écrit en HTML. Il est affiché sous forme de source plutôt que rendu : rien ici ne charge d’images ni ne suit de liens.</translation>
    </message>
    <message>
        <source>Read-only. These bytes are protected. Remove the signature, or decrypt the message, to edit them.</source>
        <translation type="vanished">Lecture seule. Ces octets sont protégés. Supprimez la signature ou déchiffrez le message pour les modifier.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1630"/>
        <source>This message could not be assembled for inspection, so there is nothing to show here. The message itself is unchanged.</source>
        <translation>Ce message n’a pas pu être assemblé pour inspection, il n’y a donc rien à afficher ici. Le message lui-même est inchangé.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1749"/>
        <source>Cannot Reply</source>
        <translation>Impossible de répondre</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1751"/>
        <source>Cannot Reply to All</source>
        <translation>Impossible de répondre à tous</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1755"/>
        <source>Cannot Forward</source>
        <translation>Impossible de faire suivre</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1762"/>
        <source>

This message itself has not been changed.</source>
        <translation>

Ce message lui-même n&apos;a pas été modifié.</translation>
    </message>
    <message>
        <source>A new message cannot be opened from here, because this view is not inside a window that holds tabs.</source>
        <translation type="vanished">Un nouveau message ne peut pas être ouvert à partir d&apos;ici, car cette vue ne se trouve pas dans une fenêtre à onglets.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1785"/>
        <source>The new message could not be assembled. This usually means a part of the original could not be re-encoded, most often an attachment.</source>
        <translation>Le nouveau message n&apos;a pas pu être assemblé. Cela signifie généralement qu&apos;une partie du message original n&apos;a pas pu être réencodée, le plus souvent une pièce jointe.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1815"/>
        <source>A tab for the new message could not be opened.</source>
        <translation>Impossible d&apos;ouvrir un onglet pour le nouveau message.</translation>
    </message>
    <message>
        <source>The new tab opened, but it is not showing a message view, so there is nowhere to put the reply. The tab can be closed.</source>
        <translation type="vanished">Le nouvel onglet s&apos;est ouvert, mais il n&apos;affiche pas de vue de message, il n&apos;y a donc aucun endroit où mettre la réponse. L&apos;onglet peut être fermé.</translation>
    </message>
    <message>
        <source>The recipients are not named, so whether you can open this cannot be told until you try.</source>
        <translation type="vanished">Les destinataires ne sont pas nommés, on ne peut donc savoir si vous pouvez ouvrir ce message qu&apos;en essayant.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2050"/>
        <source>You do not hold a private key for any of these addresses. Unless the message was also encrypted to a key that is not named here, it cannot be opened on this computer.</source>
        <translation>Vous ne détenez aucune clé privée pour ces adresses. À moins que le message n&apos;ait également été chiffré à destination d&apos;une clé qui n&apos;est pas nommée ici, il ne peut pas être ouvert sur cet ordinateur.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2059"/>
        <source>You hold the private key for %1.</source>
        <translation>Vous détenez la clé privée pour %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2060"/>
        <source>You hold private keys for %1.</source>
        <translation>Vous détenez des clés privées pour %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2125"/>
        <source>This message is signed, so it cannot be changed: an edit under a signature reads as a forgery.

Remove the signature and make it an ordinary message?</source>
        <translation>Ce message est signé, il ne peut donc pas être modifié : une édition sous une signature apparaît comme un faux.

Supprimer la signature et en faire un message ordinaire ?</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="131"/>
        <source>Encrypted, signature not checked</source>
        <translation>Chiffré, signature non vérifiée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="133"/>
        <source>Signature not checked</source>
        <translation>Signature non vérifiée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="137"/>
        <source>Encrypted, signature verified</source>
        <translation>Chiffré, signature vérifiée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="139"/>
        <source>Signature verified</source>
        <translation>Signature vérifiée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="144"/>
        <source>Only partly signed</source>
        <translation>Partiellement signé</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="147"/>
        <source>Signed by a different address</source>
        <translation>Signé par une adresse différente</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="151"/>
        <source>Signature or key expired</source>
        <translation>Signature ou clé expirée</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="155"/>
        <source>Signed by an unknown key</source>
        <translation>Signé par une clé inconnue</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="159"/>
        <source>Bad signature</source>
        <translation>Mauvaise signature</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2946"/>
        <source>signed, not checked</source>
        <translation>signé, non vérifié</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2951"/>
        <source>signed, could not be checked</source>
        <translation>signé, impossible à vérifier</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2957"/>
        <source>signature not good</source>
        <translation>signature non valide</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2985"/>
        <source>Some parts are outside the signed section of this message. They are not covered by the signature and could have been added by anyone.</source>
        <translation>Certaines parties sont en dehors de la section signée de ce message. Elles ne sont pas couvertes par la signature et auraient pu être ajoutées par n&apos;importe qui.</translation>
    </message>
    <message>
        <source>1 attachment</source>
        <translation type="vanished">1 pièce jointe</translation>
    </message>
    <message>
        <source>%1 attachments</source>
        <translation type="vanished">%1 pièces jointes</translation>
    </message>
    <message>
        <source>E-Mail Message (*.eml);;All Files (*)</source>
        <translation type="vanished">Message e-mail (*.eml);;Tous les fichiers (*)</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3213"/>
        <source>Cannot Send</source>
        <translation>Impossible d&apos;envoyer</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3371"/>
        <location filename="../EMailPageView.cpp" line="3438"/>
        <source>Attach Files</source>
        <translation>Joindre des fichiers</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3401"/>
        <source>%1 is a folder</source>
        <translation>%1 est un dossier</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3402"/>
        <source>%1 is not an ordinary file</source>
        <translation>%1 n&apos;est pas un fichier ordinaire</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3407"/>
        <source>%1 is too large (%2); the most that can be attached is %3</source>
        <translation>%1 est trop volumineux (%2) ; la taille maximale d&apos;une pièce jointe est %3</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3413"/>
        <source>%1: %2</source>
        <translation>%1 : %2</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3440"/>
        <source>Nothing was attached:

%1</source>
        <translation>Rien n&apos;a été joint :

%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3441"/>
        <source>These were not attached:

%1</source>
        <translation>Ces fichiers n&apos;ont pas été joints :

%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1018"/>
        <location filename="../EMailPageView.cpp" line="3507"/>
        <source>Open</source>
        <translation>Ouvrir</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="818"/>
        <source>Open, save and manage attachments</source>
        <translation>Ouvrir, enregistrer et gérer les pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="838"/>
        <source>More</source>
        <translation>Plus</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="839"/>
        <source>More actions for this message</source>
        <translation>Autres actions pour ce message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="854"/>
        <source>This message is open for inspection only. Turn it off in More.</source>
        <translation>Ce message est ouvert en inspection seule. Désactivez-le dans Plus.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1295"/>
        <source>This message was written in HTML and is shown formatted. Nothing is loaded from the internet: pictures from the web stay blank, and links ask before they open.</source>
        <translation>Ce message a été écrit en HTML et est affiché mis en forme. Rien n&apos;est chargé depuis Internet : les images du web restent vides et les liens demandent confirmation avant de s&apos;ouvrir.</translation>
    </message>
    <message>
        <source>Restart to Show Formatted</source>
        <translation type="vanished">Redémarrer pour afficher la version mise en forme</translation>
    </message>
    <message>
        <source>The formatted view was just installed. Restart GpgFrontend to use it.</source>
        <translation type="vanished">La vue mise en forme vient d&apos;être installée. Redémarrez GpgFrontend pour l&apos;utiliser.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2271"/>
        <source>Show Source</source>
        <translation>Afficher la source</translation>
    </message>
    <message>
        <source>Show Formatted</source>
        <translation type="vanished">Afficher la version mise en forme</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3029"/>
        <source>%1 · %2 · %3</source>
        <translation>%1 · %2 · %3</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3035"/>
        <source>%1 files · %2</source>
        <translation>%1 fichiers · %2</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3079"/>
        <source>Collapse</source>
        <translation>Replier</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3079"/>
        <source>Expand</source>
        <translation>Déplier</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3080"/>
        <source>Show only the summary</source>
        <translation>Afficher seulement le résumé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3081"/>
        <source>Show every attachment</source>
        <translation>Afficher toutes les pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3516"/>
        <source>Import Key</source>
        <translation>Importer une clé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3520"/>
        <source>Copy Name</source>
        <translation>Copier le nom</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3593"/>
        <location filename="../EMailPageView.cpp" line="3608"/>
        <location filename="../EMailPageView.cpp" line="3623"/>
        <location filename="../EMailPageView.cpp" line="3631"/>
        <source>Open Attachment</source>
        <translation>Ouvrir la pièce jointe</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3594"/>
        <source>%1 is not a kind of file this program will open for you, because opening it would mean running it or handing it to something that might.

Save it instead, and open it yourself if you are sure of where it came from.</source>
        <translation>%1 n&apos;est pas un type de fichier que ce programme peut ouvrir pour vous, car l&apos;ouvrir reviendrait à l&apos;exécuter ou à le confier à un programme qui pourrait le faire.

Enregistrez-le plutôt et ouvrez-le vous-même si vous êtes sûr de sa provenance.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3609"/>
        <source>A temporary folder to open %1 from could not be created.</source>
        <translation>Impossible de créer un dossier temporaire pour ouvrir %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3624"/>
        <source>%1 could not be written out to be opened.</source>
        <translation>%1 n&apos;a pas pu être écrit pour être ouvert.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3632"/>
        <source>Nothing on this system is registered to open %1.</source>
        <translation>Aucun programme de ce système n&apos;est enregistré pour ouvrir %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3662"/>
        <source>Remove Attachment</source>
        <translation>Retirer la pièce jointe</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3663"/>
        <source>Take out of this message:

%1

This message came from somewhere else, so unless these have been saved already this is the only copy. Removing them cannot be undone.</source>
        <translation>Retirer de ce message :

%1

Ce message provient d&apos;ailleurs ; à moins que ces fichiers aient déjà été enregistrés, il s&apos;agit de la seule copie. Leur retrait est irréversible.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3788"/>
        <source>%1 -&gt; %2</source>
        <translation>%1 -&gt; %2</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3794"/>
        <source>Saved. Some names were already taken in that folder, so these were written under a different name:

%1</source>
        <translation>Enregistré. Certains noms étaient déjà pris dans ce dossier ; ces fichiers ont donc été enregistrés sous d&apos;autres noms :

%1</translation>
    </message>
    <message>
        <source>Saved 1 file.</source>
        <translation type="vanished">1 fichier enregistré.</translation>
    </message>
    <message>
        <source>Saved %1 files.</source>
        <translation type="vanished">%1 fichiers enregistrés.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3742"/>
        <location filename="../EMailPageView.cpp" line="3751"/>
        <source>Save Attachment</source>
        <translation>Enregistrer la pièce jointe</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3752"/>
        <source>Cannot write %1.</source>
        <translation>Impossible d&apos;écrire %1.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3758"/>
        <location filename="../EMailPageView.cpp" line="3775"/>
        <location filename="../EMailPageView.cpp" line="3793"/>
        <source>Save Attachments</source>
        <translation>Enregistrer les pièces jointes</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3776"/>
        <source>Could not write: %1</source>
        <translation>Impossible d&apos;écrire : %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2412"/>
        <source>The Key ToolBox shows another key database. Switch back to it and try again.</source>
        <translation>La boîte à outils des clés affiche une autre base de données de clés. Revenez-y et réessayez.</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailPageView.cpp" line="2419"/>
        <location filename="../EMailPageView.cpp" line="2425"/>
        <source>%n key(s) selected.</source>
        <translation>
            <numerusform>%n clé sélectionnée.</numerusform>
            <numerusform>%n clés sélectionnées.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2420"/>
        <source>No usable key was found for: %1</source>
        <translation>Aucune clé utilisable trouvée pour : %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="656"/>
        <location filename="../EMailPageView.cpp" line="2411"/>
        <location filename="../EMailPageView.cpp" line="2418"/>
        <source>Select Keys</source>
        <translation>Sélectionner les clés</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="659"/>
        <source>Tick the keys of the sender and the recipients (From, To and Cc) in the Key ToolBox, ready for Encrypt.</source>
        <translation>Coche les clés de l’expéditeur et des destinataires (De, À et Cc) dans la boîte à outils des clés, prêtes pour le chiffrement.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="570"/>
        <source>Choose who this message is from</source>
        <translation>Choisissez l&apos;expéditeur de ce message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2407"/>
        <source>The signing key chosen for this address cannot be used here: %1. Choose another key when signing, or change it in the account settings.</source>
        <translation>La clé de signature choisie pour cette adresse ne peut pas être utilisée ici : %1. Choisissez une autre clé lors de la signature ou modifiez-la dans les paramètres du compte.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2418"/>
        <source>The signing key for this address expires on %1. Extend its expiry date before then to keep signing with it.</source>
        <translation>La clé de signature de cette adresse expire le %1. Prolongez sa date d&apos;expiration avant cette date pour continuer à signer avec.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2425"/>
        <source>This account also encrypts to your own key, but no key of yours for this address can be encrypted to here. You will not be able to read what you send.</source>
        <translation>Ce compte chiffre aussi avec votre propre clé, mais aucune de vos clés pour cette adresse ne peut être utilisée pour le chiffrement ici. Vous ne pourrez pas lire ce que vous envoyez.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2450"/>
        <source>No mail account is set up</source>
        <translation>Aucun compte de messagerie n&apos;est configuré</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2464"/>
        <source>alias</source>
        <translation>alias</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2466"/>
        <source>on your key</source>
        <translation>sur votre clé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2469"/>
        <source>no key</source>
        <translation>aucune clé</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2472"/>
        <source>key not usable: %1</source>
        <translation>clé inutilisable : %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4072"/>
        <source>This message answers or forwards encrypted mail, or was encrypted itself, and is not encrypted now. A draft is kept on the mail server as it is, so it was not saved there. Encrypt it first (Operations menu), or save it to a file.</source>
        <translation>Ce message répond à un courrier chiffré ou le transfère, ou était lui-même chiffré, et il n&apos;est pas chiffré actuellement. Un brouillon est conservé tel quel sur le serveur de messagerie, il n&apos;y a donc pas été enregistré. Chiffrez-le d&apos;abord (menu Opérations) ou enregistrez-le dans un fichier.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4179"/>
        <source>Save Message</source>
        <translation>Enregistrer le message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4185"/>
        <source>Save this message</source>
        <translation>Enregistrer ce message</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4188"/>
        <source>A draft in the mailbox can be opened again from the Drafts folder on any device. A file stays on this computer.</source>
        <translation>Un brouillon dans la boîte aux lettres peut être rouvert depuis le dossier Brouillons sur n&apos;importe quel appareil. Un fichier reste sur cet ordinateur.</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4198"/>
        <source>As a draft in the mailbox of %1</source>
        <translation>Comme brouillon dans la boîte aux lettres de %1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4201"/>
        <source>As an .eml file...</source>
        <translation>Comme fichier .eml...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1370"/>
        <source>Leave empty to use the signing key or your default account</source>
        <translation>Laisser vide pour utiliser la clé de signature ou votre compte par défaut</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1374"/>
        <source>Leave empty to use the encryption keys. Separate several with &quot;;&quot;</source>
        <translation>Laisser vide pour utiliser les clés de chiffrement. Séparez-en plusieurs par « ; »</translation>
    </message>
</context>
<context>
    <name>EMailSecurityView</name>
    <message>
        <location filename="../EMailSecurityView.cpp" line="76"/>
        <source>usable</source>
        <translation>utilisable</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="78"/>
        <source>expiring soon</source>
        <translation>expire bientôt</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="80"/>
        <source>expired</source>
        <translation>expirée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="82"/>
        <source>revoked</source>
        <translation>révoquée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="84"/>
        <source>disabled</source>
        <translation>désactivée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="86"/>
        <location filename="../EMailSecurityView.cpp" line="116"/>
        <source>unknown</source>
        <translation>inconnue</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="94"/>
        <source>valid</source>
        <translation>valide</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="96"/>
        <source>valid, with issues</source>
        <translation>valide, avec anomalies</translation>
    </message>
    <message>
        <source>valid, key not fully trusted</source>
        <translation type="vanished">valide, clé non entièrement fiable</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="101"/>
        <source>invalid</source>
        <translation>invalide</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="103"/>
        <source>public key missing</source>
        <translation>clé publique manquante</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="105"/>
        <source>signing key revoked</source>
        <translation>clé de signature révoquée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="108"/>
        <source>signature expired</source>
        <translation>signature expirée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="110"/>
        <source>signing key expired</source>
        <translation>clé de signature expirée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="113"/>
        <source>signing key not authorized to sign</source>
        <translation>clé de signature non autorisée à signer</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="130"/>
        <source>bad signature: signing key revoked</source>
        <translation>mauvaise signature : clé de signature révoquée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="132"/>
        <source>BAD signature: it does not match these bytes</source>
        <translation>MAUVAISE SIGNATURE : elle ne correspond pas à ces octets</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="136"/>
        <source>not accepted: the signing key is not authorized to sign by its certificate</source>
        <translation>non acceptée : le certificat n&apos;autorise pas la clé de signature à signer</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="141"/>
        <source>valid, but signed by another address</source>
        <translation>valide, mais signée par une autre adresse</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="189"/>
        <source>Item</source>
        <translation>Élément</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="189"/>
        <source>Detail</source>
        <translation>Détail</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="204"/>
        <location filename="../EMailSecurityView.cpp" line="232"/>
        <source>No message is open.</source>
        <translation>Aucun message n&apos;est ouvert.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="272"/>
        <source>Copy Value</source>
        <translation>Copier la valeur</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="277"/>
        <source>Copy Fingerprint</source>
        <translation>Copier l&apos;empreinte</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="284"/>
        <source>Copy Address</source>
        <translation>Copier l&apos;adresse</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="290"/>
        <source>Import the Key in This Message</source>
        <translation>Importer la clé de ce message</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="306"/>
        <source>Verify Signatures</source>
        <translation>Vérifier les signatures</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="307"/>
        <source>Verify Again</source>
        <translation>Vérifier à nouveau</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="362"/>
        <source>Signatures</source>
        <translation>Signatures</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="366"/>
        <source>Signature %1</source>
        <translation>Signature %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="369"/>
        <source>covers %1</source>
        <translation>couvre %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="370"/>
        <source>covers %1, nested %2 deep</source>
        <translation>couvre %1, imbriqué à %2 niveaux</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="383"/>
        <source>Result</source>
        <translation>Résultat</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="394"/>
        <source>this section is signed, but nothing has verified it yet</source>
        <translation>cette section est signée, mais rien ne l&apos;a encore vérifiée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="395"/>
        <source>this section is signed, but verifying it produced no result: the signing key may not be in your keyring</source>
        <translation>cette section est signée, mais sa vérification n&apos;a produit aucun résultat : la clé de signature n&apos;est peut-être pas dans votre trousseau de clés.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="403"/>
        <source>Unknown signer</source>
        <translation>Signataire inconnu</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="418"/>
        <source>Different address</source>
        <translation>Adresse différente</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="421"/>
        <source>the signature is valid, but the key belongs to %1 while this message says it is from %2. A valid signature says who signed the bytes, not who sent the message.</source>
        <translation>la signature est valide, mais la clé appartient à %1 alors que ce message indique qu&apos;elle provient de %2. Une signature valide indique qui a signé les octets, pas qui a envoyé le message.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="437"/>
        <source>Public key algorithm</source>
        <translation>Algorithme de clé publique</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="438"/>
        <source>Signed at</source>
        <translation>Signé le</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="444"/>
        <source>Declared hash (micalg)</source>
        <translation>Hash déclaré (micalg)</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="445"/>
        <source>Signature hash</source>
        <translation>Hash de signature</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="449"/>
        <source>Hash mismatch</source>
        <translation>Incohérence de hash</translation>
    </message>
    <message>
        <source>the message declares %1 but the signature used %2</source>
        <translation type="vanished">le message déclare %1 mais la signature a utilisé %2</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="458"/>
        <source>Warning</source>
        <translation>Avertissement</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="470"/>
        <source>Recipients</source>
        <translation>Destinataires</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="477"/>
        <source>addressed and encrypted to</source>
        <translation>adressé et chiffré à</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="507"/>
        <source>the sender chose not to record who this recipient is</source>
        <translation>l&apos;expéditeur a choisi de ne pas indiquer qui est ce destinataire</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailSecurityView.cpp" line="563"/>
        <source>%n key(s)</source>
        <translation>
            <numerusform>%n clé</numerusform>
            <numerusform>%n clés</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="683"/>
        <source>This message claims to use OpenPGP, but its structure does not follow RFC 3156.</source>
        <translation>Ce message prétend utiliser OpenPGP, mais sa structure n&apos;est pas conforme à la RFC 3156.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="725"/>
        <source>There is nothing further to report about this message.</source>
        <translation>Il n&apos;y a rien d&apos;autre à signaler à propos de ce message.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="496"/>
        <source>Key %1</source>
        <translation>Clé %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="98"/>
        <source>valid, but key not fully trusted</source>
        <translation>valide, mais la clé n&apos;est pas entièrement fiable</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="451"/>
        <source>the message declares %1, but the signature used %2</source>
        <translation>le message déclare %1, mais la signature a utilisé %2</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="487"/>
        <source>in %1, but not encrypted to it: they cannot read this message</source>
        <translation>dans %1, mais non chiffré pour ce destinataire : ils ne peuvent pas lire ce message</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="499"/>
        <source>encrypted to, but not in the visible headers</source>
        <translation>chiffré à, mais pas dans les en-têtes visibles</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="504"/>
        <source>Hidden recipient</source>
        <translation>Destinataire masqué</translation>
    </message>
    <message>
        <source>the sender chose not to record who this is</source>
        <translation type="vanished">l&apos;expéditeur a choisi de ne pas indiquer de qui il s&apos;agit</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="259"/>
        <location filename="../EMailSecurityView.cpp" line="262"/>
        <location filename="../EMailSecurityView.cpp" line="436"/>
        <location filename="../EMailSecurityView.cpp" line="514"/>
        <location filename="../EMailSecurityView.cpp" line="584"/>
        <source>Fingerprint</source>
        <translation>Empreinte</translation>
    </message>
    <message>
        <source>in %1, but not encrypted to it: they cannot read this</source>
        <translation type="vanished">dans %1, mais pas chiffré à cette clé : ils ne peuvent pas lire ceci</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="521"/>
        <location filename="../EMailSecurityView.cpp" line="614"/>
        <source>Note</source>
        <translation>Remarque</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="523"/>
        <source>the engine reported the primary key rather than the encryption subkey actually used</source>
        <translation>le moteur a signalé la clé primaire plutôt que la sous-clé de chiffrement réellement utilisée</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="534"/>
        <source>Keys for these addresses</source>
        <translation>Clés pour ces adresses</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="553"/>
        <source>no key found</source>
        <translation>aucune clé trouvée</translation>
    </message>
    <message>
        <source>1 key</source>
        <translation type="vanished">1 clé</translation>
    </message>
    <message>
        <source>%1 keys</source>
        <translation type="vanished">%1 clés</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="578"/>
        <source>key is %1</source>
        <translation>la clé est %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="595"/>
        <source>Identity</source>
        <translation>Identité</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="599"/>
        <source>this address is on a REVOKED user ID of the key</source>
        <translation>cette adresse se trouve sur un ID utilisateur révoqué de la clé</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="603"/>
        <source>this address is the key&apos;s primary user ID</source>
        <translation>cette adresse est l&apos;ID utilisateur principal de la clé</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="608"/>
        <source>this address is a secondary user ID of the key</source>
        <translation>cette adresse est un ID utilisateur secondaire de la clé</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="615"/>
        <source>this key cannot be used for encryption</source>
        <translation>cette clé ne peut pas être utilisée pour le chiffrement</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="628"/>
        <source>What stands out</source>
        <translation>Ce qui ressort</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="668"/>
        <source>This message is not signed or encrypted.</source>
        <translation>Ce message n&apos;est ni signé ni chiffré.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="671"/>
        <source>This message carries a signature.</source>
        <translation>Ce message comporte une signature.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="674"/>
        <source>This message is encrypted.</source>
        <translation>Ce message est chiffré.</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="678"/>
        <source>This message is encrypted and carries a signature.</source>
        <translation>Ce message est chiffré et comporte une signature.</translation>
    </message>
    <message>
        <source>This message claims to use OpenPGP but its structure does not follow RFC 3156.</source>
        <translation type="vanished">Ce message prétend utiliser OpenPGP mais sa structure ne suit pas la RFC 3156.</translation>
    </message>
</context>
<context>
    <name>EMailSendDialog</name>
    <message>
        <location filename="../EMailSendDialog.cpp" line="537"/>
        <source>%1 is not this account&apos;s address: the server may refuse it, or the recipient may take it for forged.</source>
        <translation>%1 n’est pas l’adresse de ce compte : le serveur peut la refuser, ou le destinataire peut la croire falsifiée.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="83"/>
        <source>Send message</source>
        <translation>Envoyer le message</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="170"/>
        <source>(no subject)</source>
        <translation>(sans objet)</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="175"/>
        <source>Ready to send. Nothing has left this computer yet.</source>
        <translation>Prêt à envoyer. Rien n&apos;a encore quitté cet ordinateur.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="194"/>
        <source>Message</source>
        <translation>Message</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="208"/>
        <source>From</source>
        <translation>De</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="214"/>
        <source>To</source>
        <translation>À</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="215"/>
        <source>No visible recipients</source>
        <translation>Aucun destinataire visible</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="221"/>
        <source>Blind copies</source>
        <translation>Copies cachées</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailSendDialog.cpp" line="227"/>
        <source>%1, %n attachment(s)</source>
        <translation>
            <numerusform>%1, %n pièce jointe</numerusform>
            <numerusform>%1, %n pièces jointes</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="229"/>
        <source>Contains</source>
        <translation>Contient</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="233"/>
        <source>Protection</source>
        <translation>Protection</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="235"/>
        <source>Encrypted</source>
        <translation>Chiffré</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="237"/>
        <source>Signed, not encrypted</source>
        <translation>Signé, non chiffré</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="239"/>
        <source>Not encrypted or signed</source>
        <translation>Ni chiffré ni signé</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="264"/>
        <source>Send using</source>
        <translation>Envoyer via</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="299"/>
        <source>Result</source>
        <translation>Résultat</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="331"/>
        <source>Submission</source>
        <translation>Soumission</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="342"/>
        <source>Copy in Sent</source>
        <translation>Copie dans Envoyés</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="519"/>
        <source>No password is stored for this account, so nothing can be sent through it. Set the password in Settings, under Mail Accounts.</source>
        <translation>Aucun mot de passe n&apos;est enregistré pour ce compte, donc rien ne peut être envoyé via celui-ci. Définissez le mot de passe dans Paramètres, sous Comptes de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="528"/>
        <source>%1 port %2 · %3</source>
        <translation>%1 port %2 · %3</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="335"/>
        <location filename="../EMailSendDialog.cpp" line="344"/>
        <source>Stop</source>
        <translation>Arrêter</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="357"/>
        <source>Details</source>
        <translation>Détails</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="366"/>
        <source>Copy details</source>
        <translation>Copier les détails</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="414"/>
        <source>These addresses are given to the outgoing server only. They do not appear in the message, so no other recipient can see them.</source>
        <translation>Ces adresses ne sont transmises qu’au serveur sortant. Elles n’apparaissent pas dans le message, donc aucun autre destinataire ne peut les voir.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="450"/>
        <source>Send</source>
        <translation>Envoyer</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="452"/>
        <source>Cancel</source>
        <translation>Annuler</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="501"/>
        <source>No outgoing account is configured.</source>
        <translation>Aucun compte sortant n’est configuré.</translation>
    </message>
    <message>
        <source>No password is stored for this account, so nothing can be sent through it. Set the password in Settings, under Mail Accounts, and turn on the option to remember it.</source>
        <translation type="vanished">Aucun mot de passe n’est enregistré pour ce compte, donc rien ne peut être envoyé via celui-ci. Définissez le mot de passe dans Paramètres, sous Comptes de messagerie, et activez l’option permettant de le mémoriser.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="566"/>
        <source>Close</source>
        <translation>Fermer</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="567"/>
        <source>Sending. This window will say what happened.</source>
        <translation>Envoi en cours. Cette fenêtre indiquera ce qui s&apos;est passé.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="668"/>
        <source>This account is set up for sending only, so there is no mailbox to keep a copy in.</source>
        <translation>Ce compte est configuré pour l&apos;envoi uniquement, il n&apos;y a donc pas de boîte aux lettres pour y conserver une copie.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="745"/>
        <source>a copy was put in %1, but it cannot be looked up afterwards: this message carries no Message-ID. A message sent exactly as it arrived is never given one, because adding it would change bytes a signature may cover.</source>
        <translation>une copie a été placée dans %1, mais elle ne peut pas être retrouvée ensuite : ce message ne comporte pas de Message-ID. Un message envoyé exactement tel qu&apos;il est arrivé n&apos;en reçoit jamais, car l&apos;ajouter modifierait des octets qu&apos;une signature pourrait couvrir.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="760"/>
        <source>no Sent folder could be identified for this account.</source>
        <translation>Aucun dossier « Envoyés » n&apos;a pu être identifié pour ce compte.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="766"/>
        <source>the copy could not be written to the mailbox.</source>
        <translation>la copie n&apos;a pas pu être écrite dans la boîte aux lettres.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="767"/>
        <source>the copy could not be written to the mailbox: %1</source>
        <translation>la copie n&apos;a pas pu être écrite dans la boîte aux lettres : %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="800"/>
        <source>Stopping...</source>
        <translation>Arrêt en cours...</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="811"/>
        <source>Still sending</source>
        <translation>Toujours en cours d&apos;envoi</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="812"/>
        <source>This message is still being sent.</source>
        <translation>Ce message est toujours en cours d&apos;envoi.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="814"/>
        <source>The server may already have accepted it. If you close this window now, you will not find out whether it was delivered, and sending it again could deliver it twice.</source>
        <translation>Le serveur a peut-être déjà accepté le message. Si vous fermez cette fenêtre maintenant, vous ne saurez pas s&apos;il a été remis, et l&apos;envoyer à nouveau pourrait le remettre deux fois.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="817"/>
        <source>Keep Waiting</source>
        <translation>Continuer à attendre</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="818"/>
        <source>Close Anyway</source>
        <translation>Fermer quand même</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="869"/>
        <source>Not sent yet</source>
        <translation>Pas encore envoyé</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="872"/>
        <source>Sending...</source>
        <translation>Envoi...</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="876"/>
        <source>Unknown. The connection was lost after the message had been sent, so the server may or may not have accepted it. Check the Sent folder or the recipient before sending again: resending may deliver it twice.</source>
        <translation>Inconnu. La connexion a été perdue après l&apos;envoi du message, le serveur a donc pu ou non l&apos;accepter. Vérifiez le dossier Envoyés ou le destinataire avant de renvoyer : un renvoi pourrait le délivrer deux fois.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="882"/>
        <source>Yes, accepted by the outgoing mail server</source>
        <translation>Oui, accepté par le serveur de courrier sortant</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="896"/>
        <source>Not saved</source>
        <translation>Non enregistré</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="901"/>
        <source>Saving a copy to Sent...</source>
        <translation>Enregistrement d&apos;une copie dans Envoyés...</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="920"/>
        <source>No copy was kept.</source>
        <translation>Aucune copie n&apos;a été conservée.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="921"/>
        <source>The message was sent, but %1</source>
        <translation>Le message a été envoyé, mais %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="1001"/>
        <source>Sent at %1</source>
        <extracomment>%1 is the time of day it was sent, such as 10:42.</extracomment>
        <translation>Envoyé à %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="1003"/>
        <source>Sent at %1 · copy in %2</source>
        <extracomment>%1 is the time of day it was sent; %2 is the Sent folder.</extracomment>
        <translation>Envoyé à %1 · copie dans %2</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="677"/>
        <source>No password is stored for this account, so its mailbox could not be opened.</source>
        <translation>Aucun mot de passe n&apos;est enregistré pour ce compte, sa boîte aux lettres n&apos;a donc pas pu être ouverte.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="787"/>
        <source>The mailbox could not be reached.</source>
        <translation>Impossible de joindre la boîte aux lettres.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="788"/>
        <source>The mailbox could not be reached: %1</source>
        <translation>Impossible de joindre la boîte aux lettres : %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="897"/>
        <source>Waits until the message is sent</source>
        <translation>Attend que le message soit envoyé</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="909"/>
        <source>Yes, your mail server had already filed it in %1</source>
        <translation>Oui, votre serveur de messagerie l&apos;avait déjà classé dans %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="911"/>
        <source>Yes, saved to %1</source>
        <translation>Oui, enregistré dans %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="926"/>
        <source>Stopped: no copy was kept. The message was still sent.</source>
        <translation>Arrêté : aucune copie n&apos;a été conservée. Le message a quand même été envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="964"/>
        <source>It is not known whether this was sent.</source>
        <translation>On ne sait pas si ce message a été envoyé.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="966"/>
        <source>Handed to the outgoing mail server.</source>
        <translation>Transmis au serveur de messagerie sortant.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="968"/>
        <source>Not sent.</source>
        <translation>Non envoyé.</translation>
    </message>
    <message>
        <source>Close (%1)</source>
        <translation type="vanished">Fermer (%1)</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="752"/>
        <source>a copy was put in %1, but the server failed before it could be looked up there. Check the folder before filing it again.</source>
        <translation>une copie a été placée dans %1, mais le serveur a échoué avant qu&apos;elle puisse y être retrouvée. Vérifiez le dossier avant de le classer à nouveau.</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="889"/>
        <source>Nothing to save: it was not sent</source>
        <translation>Rien à enregistrer : le message n&apos;a pas été envoyé</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="208"/>
        <source>From:</source>
        <translation>De :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="214"/>
        <source>To:</source>
        <translation>À :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="221"/>
        <source>Blind copies:</source>
        <translation>Copies cachées :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="229"/>
        <source>Size:</source>
        <translation>Taille :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="233"/>
        <source>Protection:</source>
        <translation>Protection :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="245"/>
        <source>Send using:</source>
        <translation>Envoyer via :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="325"/>
        <source>Submission:</source>
        <translation>Soumission :</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="336"/>
        <source>Copy in Sent:</source>
        <translation>Copie dans Envoyés :</translation>
    </message>
</context>
<context>
    <name>EMailStructureView</name>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Part</source>
        <translation>Partie</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Name</source>
        <translation>Nom</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Size</source>
        <translation>Taille</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Encoding</source>
        <translation>Encodage</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Covered by</source>
        <translation>Couvert par</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="90"/>
        <location filename="../EMailStructureView.cpp" line="262"/>
        <source>No message is open.</source>
        <translation>Aucun message n&apos;est ouvert.</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="166"/>
        <source>Save Part...</source>
        <translation>Enregistrer la partie...</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="175"/>
        <source>Import This Key</source>
        <translation>Importer cette clé</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="179"/>
        <source>Copy Content-Type</source>
        <translation>Copier le type de contenu</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="180"/>
        <source>Copy Name</source>
        <translation>Copier le nom</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="182"/>
        <source>Copy SHA-256</source>
        <translation>Copier SHA-256</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="215"/>
        <location filename="../EMailStructureView.cpp" line="223"/>
        <source>Save Part</source>
        <translation>Enregistrer la partie</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="224"/>
        <source>Could not write %1.</source>
        <translation>Impossible d&apos;écrire %1.</translation>
    </message>
    <message>
        <source>Cannot write %1.</source>
        <translation type="vanished">Impossible d&apos;écrire %1.</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="251"/>
        <source>SHA-256 of this part: %1</source>
        <translation>SHA-256 de cette partie : %1</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="273"/>
        <source>signature %1</source>
        <translation>signature %1</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="308"/>
        <source>Where the signature sits in the message, not whether it is valid. The Security tab shows that.</source>
        <translation>Position de la signature dans le message, et non sa validité. L&apos;onglet Sécurité l&apos;indique.</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="313"/>
        <source>not covered</source>
        <translation>non couvert</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="320"/>
        <source>OpenPGP control part</source>
        <translation>Partie de contrôle OpenPGP</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="323"/>
        <source>An OpenPGP key, which can be imported.</source>
        <translation>Une clé OpenPGP pouvant être importée.</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="327"/>
        <source>Content-ID: %1</source>
        <translation>Content-ID : %1</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="348"/>
        <source>This message has no parts to show.</source>
        <translation>Ce message ne contient aucune partie à afficher.</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="352"/>
        <source>This message carries no signed section.</source>
        <translation>Ce message ne contient aucune section signée.</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="360"/>
        <source>Signature %1 covers %2 (declared %3)</source>
        <translation>La signature %1 couvre %2 (déclaré %3)</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="364"/>
        <source>no algorithm</source>
        <translation>Aucun algorithme</translation>
    </message>
</context>
<context>
    <name>EMailTransport</name>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1281"/>
        <source>That search text cannot be sent</source>
        <translation>Ce texte de recherche ne peut pas être envoyé</translation>
    </message>
    <message>
        <source>A search may only contain ordinary ASCII characters, with no line breaks. Try searching for a shorter part of the word.</source>
        <translation type="vanished">Une recherche ne peut contenir que des caractères ASCII ordinaires, sans saut de ligne. Essayez de rechercher une partie plus courte du mot.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1283"/>
        <source>A search may not contain line breaks or control characters.</source>
        <translation>Une recherche ne peut pas contenir de sauts de ligne ni de caractères de contrôle.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1414"/>
        <location filename="../EMailImapWorker.cpp" line="1512"/>
        <source>That message is no longer in this folder</source>
        <translation>Ce message n&apos;est plus dans ce dossier</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1416"/>
        <source>It was moved or deleted after this list was loaded. Refresh the folder to see what is there now.</source>
        <translation>Il a été déplacé ou supprimé après le chargement de cette liste. Actualisez le dossier pour voir ce qu&apos;il contient maintenant.</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1432"/>
        <source>That message is too large to open</source>
        <translation>Ce message est trop volumineux pour être ouvert</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="89"/>
        <source>The server&apos;s certificate is for a different host</source>
        <translation>Le certificat du serveur est pour un hôte différent</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="91"/>
        <source>The certificate the server presented does not name the host you configured. This is what an interception looks like, so the connection was refused. Check the host name for a typo.</source>
        <translation>Le certificat le serveur présente ne nomme pas l&apos;hôte que vous avez configuré. C&apos;est à cela que ressemble une interception, donc la connexion a été refusée. Vérifiez que le nom d&apos;hôte ne contient pas de faute de frappe.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="102"/>
        <source>The server&apos;s certificate is not currently valid</source>
        <translation>Le certificat du serveur n&apos;est actuellement pas valide</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="104"/>
        <source>The certificate has expired or is not valid yet. If your computer&apos;s clock is wrong, fix that first; otherwise the server&apos;s certificate needs renewing. This cannot be bypassed by trusting the certificate.</source>
        <translation>Le certificat a expiré ou n&apos;est pas encore valide. Si l&apos;horloge de votre ordinateur est fausse, corrigez-la d&apos;abord ; sinon, le certificat du serveur doit être renouvelé. Cela ne peut pas être contourné en accordant votre confiance au certificat.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="116"/>
        <source>The server&apos;s certificate is not trusted</source>
        <translation>Le certificat du serveur n&apos;est pas approuvé</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="118"/>
        <source>The certificate was not issued by an authority your system trusts. That is expected for a self-hosted server with its own certificate. You can examine it and choose to trust this exact certificate for this account.</source>
        <translation>Le certificat n&apos;a pas été délivré par une autorité à laquelle votre système fait confiance. C&apos;est normal pour un serveur auto-hébergé avec son propre certificat. Vous pouvez l&apos;examiner et choisir de faire confiance à ce certificat précis pour ce compte.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="129"/>
        <source>The server&apos;s certificate could not be read</source>
        <translation>Le certificat du serveur n&apos;a pas pu être lu.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="131"/>
        <source>The certificate is of a type this application cannot verify, so the connection was refused.</source>
        <translation>Le certificat est d&apos;un type que cette application ne peut pas vérifier, donc la connexion a été refusée.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="143"/>
        <source>The server&apos;s certificate has been distrusted</source>
        <translation>Le certificat du serveur n&apos;est plus approuvé</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="145"/>
        <source>Your system reports that this certificate was revoked or that it must not be trusted, so the connection was refused. This cannot be bypassed by trusting the certificate. Contact the mail provider.</source>
        <translation>Votre système indique que ce certificat a été révoqué ou qu&apos;il ne doit pas être approuvé, donc la connexion a été refusée. Cela ne peut pas être contourné en accordant votre confiance au certificat. Contactez le fournisseur de messagerie.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="155"/>
        <source>The server&apos;s certificate was rejected</source>
        <translation>Le certificat du serveur a été rejeté.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="157"/>
        <source>The certificate could not be verified, so the connection was refused.</source>
        <translation>Le certificat n&apos;a pas pu être vérifié, donc la connexion a été refusée.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="185"/>
        <source>The server rejected the sender address</source>
        <translation>Le serveur a rejeté l&apos;adresse de l&apos;expéditeur.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="187"/>
        <source>The outgoing server would not accept mail from this address. It usually means the address does not match the account you signed in with.</source>
        <translation>Le serveur sortant n&apos;a pas accepté le courrier envoyé depuis cette adresse. Cela signifie généralement que l&apos;adresse ne correspond pas au compte avec lequel vous êtes connecté.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="200"/>
        <source>The server rejected a recipient</source>
        <translation>Le serveur a refusé un destinataire</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="202"/>
        <source>The server rejected the recipient %1</source>
        <translation>Le serveur a refusé le destinataire %1</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="208"/>
        <source>The message was not sent to anyone. The server refused this recipient, and sending stops at the first refusal. Correct or remove the address and send again.</source>
        <translation>Le message n&apos;a été envoyé à personne. Le serveur a refusé ce destinataire, et l&apos;envoi s&apos;arrête au premier refus. Corrigez ou supprimez l&apos;adresse et renvoyez.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="218"/>
        <source>The server rejected the message</source>
        <translation>Le serveur a refusé le message</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="220"/>
        <source>The outgoing server accepted the sender and recipients but refused the message itself. Its reply is shown below and usually explains why, often because of a size limit or a content policy.</source>
        <translation>Le serveur sortant a accepté l&apos;expéditeur et les destinataires, mais a refusé le message lui-même. Sa réponse est affichée ci-dessous et explique généralement la raison, souvent à cause d&apos;une limite de taille ou d&apos;une politique de contenu.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="230"/>
        <source>The server refused to start an encrypted connection</source>
        <translation>Le serveur a refusé de démarrer une connexion chiffrée</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="233"/>
        <source>The connection was closed rather than continued unencrypted. Check whether this server expects a different security setting or port.</source>
        <translation>La connexion a été fermée plutôt que de continuer sans chiffrement. Vérifiez si ce serveur attend un paramètre de sécurité ou un port différent.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="243"/>
        <location filename="../EMailNetError.cpp" line="414"/>
        <source>Sign-in was refused</source>
        <translation>L&apos;authentification a été refusée</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="244"/>
        <source>The server did not accept the username and password.</source>
        <translation>Le serveur n&apos;a pas accepté le nom d&apos;utilisateur et le mot de passe.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="265"/>
        <source>The folder is no longer on the server; another mail program may have deleted or renamed it.</source>
        <translation>Le dossier n&apos;existe plus sur le serveur ; un autre programme de messagerie l&apos;a peut-être supprimé ou renommé.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="271"/>
        <source>A folder with this name is already there.</source>
        <translation>Un dossier portant ce nom existe déjà.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="275"/>
        <source>The server does not allow it.</source>
        <translation>Le serveur ne l&apos;autorise pas.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="279"/>
        <source>A limit of the server was reached.</source>
        <translation>Une limite du serveur a été atteinte.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="283"/>
        <source>The server is busy with it. Try again in a moment.</source>
        <translation>Le serveur est occupé. Réessayez dans un instant.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="292"/>
        <source>The messages could not be moved</source>
        <translation>Les messages n&apos;ont pas pu être déplacés</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="299"/>
        <source>The change could not be saved on the server</source>
        <translation>La modification n&apos;a pas pu être enregistrée sur le serveur</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="306"/>
        <source>The messages could not be deleted</source>
        <translation>Les messages n&apos;ont pas pu être supprimés</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="315"/>
        <source>The folder could not be created</source>
        <translation>Le dossier n&apos;a pas pu être créé</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="318"/>
        <source>The folder could not be renamed</source>
        <translation>Le dossier n&apos;a pas pu être renommé</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="321"/>
        <source>The folder could not be deleted</source>
        <translation>Le dossier n&apos;a pas pu être supprimé</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="330"/>
        <location filename="../EMailNetError.cpp" line="440"/>
        <source>The folder could not be opened</source>
        <translation>Le dossier n&apos;a pas pu être ouvert</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="337"/>
        <source>The search could not be completed</source>
        <translation>La recherche n&apos;a pas pu être terminée</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="344"/>
        <location filename="../EMailNetError.cpp" line="449"/>
        <source>The message could not be retrieved</source>
        <translation>Le message n&apos;a pas pu être récupéré</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="350"/>
        <source>The server rejected a command</source>
        <translation>Le serveur a rejeté une commande</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="372"/>
        <source>The outcome is unknown</source>
        <translation>Le résultat est inconnu</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="383"/>
        <location filename="../EMailNetError.cpp" line="536"/>
        <source>Stopped</source>
        <translation>Arrêté</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="398"/>
        <source>The server stopped responding</source>
        <translation>Le serveur a cessé de répondre</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="415"/>
        <source>The server did not accept the username and password. If this account belongs to a provider that requires signing in through its own web page, an ordinary password will not work and you will need an app-specific password instead.</source>
        <translation>Le serveur n&apos;a pas accepté le nom d&apos;utilisateur et le mot de passe. Si ce compte appartient à un fournisseur qui exige une connexion par l&apos;intermédiaire de sa propre page web, un mot de passe ordinaire ne fonctionnera pas et vous devrez utiliser un mot de passe spécifique à l&apos;application à la place.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="431"/>
        <source>The message is too large for this server</source>
        <translation>Le message est trop volumineux pour ce serveur</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="458"/>
        <source>The server sent an unexpected response</source>
        <translation>Le serveur a envoyé une réponse inattendue</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="472"/>
        <source>The server could not be found</source>
        <translation>Le serveur est introuvable</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="474"/>
        <source>The host name did not resolve. Check it for a typo and check that this computer is online.</source>
        <translation>Le nom d&apos;hôte n&apos;a pas pu être résolu. Vérifiez qu&apos;il ne comporte pas de faute de frappe et que cet ordinateur est en ligne.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="482"/>
        <source>The server could not be reached</source>
        <translation>Le serveur est inaccessible</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="484"/>
        <source>The host resolved but refused or ignored the connection. Check the port and security settings, and whether a firewall is in the way.</source>
        <translation>L&apos;hôte a été résolu, mais il a refusé ou ignoré la connexion. Vérifiez le port et les paramètres de sécurité, ainsi que l&apos;éventuelle présence d&apos;un pare-feu.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="494"/>
        <source>The encrypted connection could not be established</source>
        <translation>La connexion chiffrée n&apos;a pas pu être établie</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="496"/>
        <source>The server and this application could not agree on how to secure the connection. A server that only offers outdated encryption will fail here, which is deliberate.</source>
        <translation>Le serveur et cette application n&apos;ont pas pu s’accorder sur la sécurisation de la connexion. Un serveur qui ne propose qu’un chiffrement obsolète échouera ici, ce qui est voulu.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="514"/>
        <source>The operation failed</source>
        <translation>L’opération a échoué</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="522"/>
        <source>%1 would not start an encrypted connection</source>
        <translation>%1 n’a pas démarré de connexion chiffrée</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="525"/>
        <source>The connection was closed rather than continued unencrypted, so your password was never sent. Check whether this server expects a different security setting or a different port.</source>
        <translation>La connexion a été fermée plutôt que poursuivie sans chiffrement, votre mot de passe n’a donc jamais été envoyé. Vérifiez si ce serveur attend un autre paramètre de sécurité ou un autre port.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="543"/>
        <source>This folder changed on the server</source>
        <translation>Ce dossier a changé sur le serveur</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="545"/>
        <source>It was re-created after its list was read, so this message may now be another one. The list is read again.</source>
        <translation>Il a été recréé après la lecture de sa liste, ce message peut donc désormais en être un autre. La liste est relue.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="555"/>
        <source>The connection to the server was lost</source>
        <translation>La connexion au serveur a été perdue</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="557"/>
        <source>Try again to connect once more. If it keeps happening, check that this computer is online and the server is running.</source>
        <translation>Réessayez de vous connecter une nouvelle fois. Si le problème persiste, vérifiez que cet ordinateur est en ligne et que le serveur fonctionne.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="570"/>
        <source>Something went wrong inside this application</source>
        <translation>Un problème est survenu dans cette application.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="343"/>
        <source>Sign-in was not attempted</source>
        <translation>Connexion non tentée</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="346"/>
        <source>The connection is not encrypted, so your password was never sent. Choose a Security setting that encrypts the connection.</source>
        <translation>La connexion n&apos;est pas chiffrée, votre mot de passe n&apos;a donc jamais été envoyé. Choisissez un réglage de sécurité qui chiffre la connexion.</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="359"/>
        <source>The server offers no way to sign in with a password</source>
        <translation>Le serveur ne propose pas de connexion par mot de passe</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="362"/>
        <source>This application signs in with a password, and the server does not offer that here, so your password was never sent. Some providers only allow signing in through their own web page.</source>
        <translation>Cette application se connecte avec un mot de passe, ce que le serveur ne propose pas ici : votre mot de passe n&apos;a donc jamais été envoyé. Certains fournisseurs n&apos;autorisent la connexion que depuis leur propre page web.</translation>
    </message>
</context>
<context>
    <name>EMailWizard</name>
    <message>
        <location filename="../EMailWizardWidgets.cpp" line="111"/>
        <source>Step %1 of %2: %3</source>
        <translation>Étape %1 sur %2 : %3</translation>
    </message>
    <message>
        <location filename="../EMailWizardWidgets.cpp" line="312"/>
        <source>Back</source>
        <translation>Retour</translation>
    </message>
    <message>
        <location filename="../EMailWizardWidgets.cpp" line="313"/>
        <source>Continue</source>
        <translation>Continuer</translation>
    </message>
</context>
<context>
    <name>ModuleEMail</name>
    <message>
        <location filename="../EMailModule.cpp" line="383"/>
        <source>E-Mail</source>
        <translation>E-mail</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="384"/>
        <source>E-Mail Message (*.eml);;All Files (*)</source>
        <translation>Message e-mail (*.eml);;Tous les fichiers (*)</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="389"/>
        <source>Mail Accounts</source>
        <translation>Comptes de messagerie</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="390"/>
        <source>mail,email,imap,smtp,account,send</source>
        <translation>mail,email,imap,smtp,account,send,courriel,messagerie,compte,envoyer</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="395"/>
        <location filename="../EMailModule.cpp" line="1649"/>
        <source>Mailbox</source>
        <translation>Boîte aux lettres</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="395"/>
        <source>mail,email,inbox,imap,read</source>
        <translation>mail,email,inbox,imap,read,courriel,boîte de réception,lire</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1650"/>
        <source>Read the mail of your accounts in a tab.</source>
        <translation>Lisez le courrier de vos comptes dans un onglet.</translation>
    </message>
    <message>
        <source>IMAP Controller</source>
        <translation type="vanished">Contrôleur IMAP</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1628"/>
        <source>Mail Editor</source>
        <translation>Éditeur de courriel</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1629"/>
        <source>Open a new text editor for email.</source>
        <translation>Ouvrir un nouvel éditeur de texte pour courriel.</translation>
    </message>
    <message>
        <source>Open IMAP Controller</source>
        <translation type="vanished">Ouvrir le contrôleur IMAP</translation>
    </message>
    <message>
        <source>Open IMAP Controller Dialog</source>
        <translation type="vanished">Ouvrir la boîte de dialogue du contrôleur IMAP</translation>
    </message>
    <message>
        <source>No mail account</source>
        <translation type="vanished">Aucun compte de courriel</translation>
    </message>
    <message>
        <source>Configure a mail account with IMAP enabled in Settings first.</source>
        <translation type="vanished">Configurez d&apos;abord un compte de courriel avec IMAP activé dans les paramètres.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2471"/>
        <source>Signed part no longer in canonical form</source>
        <translation>La partie signée n&apos;est plus sous forme canonique</translation>
    </message>
    <message>
        <source>The signed part contains line endings that are not CRLF, which is not the form a signature is computed over. Something rewrote this message after it was signed, normally a program that changed line endings while saving or copying it rather than an attack. The signature cannot verify against these bytes, and importing the sender&apos;s key will not change that. Checking it needs the original, unmodified message.</source>
        <translation type="vanished">La partie signée contient des fins de ligne qui ne sont pas des CRLF, ce qui n&apos;est pas la forme sur laquelle une signature est calculée. Quelque chose a réécrit ce message après sa signature, généralement un programme qui a modifié les fins de ligne lors de l&apos;enregistrement ou de la copie, plutôt qu&apos;une attaque. La signature ne peut pas être vérifiée sur ces octets, et importer la clé de l&apos;expéditeur n&apos;y changera rien. Pour la vérifier, il faut le message d&apos;origine, non modifié.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2493"/>
        <source>Duplicate %1 header</source>
        <translation>En-tête %1 en double</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2494"/>
        <source>This message carries %1 copies of a header that may appear only once. Different mail programs pick different copies, so what you see here may not be what another reader sees.</source>
        <translation>Ce message contient %1 copies d&apos;un en-tête qui ne peut apparaître qu&apos;une seule fois. Différents programmes de messagerie sélectionnent des copies différentes, ce que vous voyez ici peut donc différer de ce qu&apos;un autre lecteur verra.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2507"/>
        <source>Address may be disguised</source>
        <translation>L&apos;adresse peut être déguisée</translation>
    </message>
    <message>
        <source>The domain in &quot;%1&quot; uses characters that can be drawn to look like a different, familiar address.</source>
        <translation type="vanished">Le domaine dans « %1 » utilise des caractères qui peuvent être conçus pour ressembler à une autre adresse connue.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2522"/>
        <source>Replies go somewhere else</source>
        <translation>Les réponses vont ailleurs</translation>
    </message>
    <message>
        <source>This message is from &quot;%1&quot; but replies would be sent to &quot;%2&quot;, which is a different domain.</source>
        <translation type="vanished">Ce message provient de « %1 », mais les réponses seraient envoyées à « %2 », qui est un domaine différent.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2343"/>
        <source>On %1, %2 wrote:</source>
        <translation>Le %1, %2 a écrit :</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2345"/>
        <source>%1 wrote:</source>
        <translation>%1 a écrit :</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2472"/>
        <source>The signed part contains line endings that are not CRLF, which is not the form the signature was computed over. Something rewrote this message after it was signed, usually a program that changed line endings while saving or copying it, not an attack. The signature cannot verify against these bytes, and importing the sender&apos;s key will not change that. Checking it needs the original, unmodified message.</source>
        <translation>La partie signée contient des fins de ligne qui ne sont pas au format CRLF, ce qui ne correspond pas à la forme sur laquelle la signature a été calculée. Quelque chose a réécrit ce message après sa signature, généralement un programme qui a modifié les fins de ligne lors de l&apos;enregistrement ou de la copie, et non une attaque. La signature ne peut pas être vérifiée à partir de ces octets, et l&apos;importation de la clé de l&apos;expéditeur n&apos;y changera rien. La vérification nécessite le message original non modifié.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2508"/>
        <source>The domain in &quot;%1&quot; uses characters that can be made to look like a different, familiar address.</source>
        <translation>Le domaine « %1 » utilise des caractères qui peuvent être conçus pour ressembler à une autre adresse connue.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2523"/>
        <source>This message is from &quot;%1&quot;, but replies would be sent to &quot;%2&quot;, which is a different domain.</source>
        <translation>Ce message provient de « %1 », mais les réponses seraient envoyées à « %2 », qui est un domaine différent.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2537"/>
        <source>Malformed signed section</source>
        <translation>Section signée malformée</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2538"/>
        <source>A signed section must contain exactly two parts; this one contains %1. It may not verify, and what it covers is ambiguous.</source>
        <translation>Une section signée doit contenir exactement deux parties ; celle-ci en contient %1. Elle pourrait ne pas être vérifiable et ce qu&apos;elle couvre est ambigu.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2546"/>
        <source>Malformed encrypted section</source>
        <translation>Section chiffrée malformée</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2547"/>
        <source>An encrypted section must contain exactly two parts; this one contains %1.</source>
        <translation>Une section chiffrée doit contenir exactement deux parties ; celle-ci en contient %1.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2559"/>
        <source>Not everything is signed</source>
        <translation>Tout n&apos;est pas signé</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2560"/>
        <source>%n part(s) of this message sit outside the signature. They arrived unauthenticated and could have been added or changed by anyone in the path.</source>
        <translation>
            <numerusform>%n partie de ce message se trouve en dehors de la signature. Elle est arrivée non authentifiée et a pu être ajoutée ou modifiée par n&apos;importe qui en cours de route.</numerusform>
            <numerusform>%n parties de ce message se trouvent en dehors de la signature. Elles sont arrivées non authentifiées et ont pu être ajoutées ou modifiées par n&apos;importe qui en cours de route.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2607"/>
        <source>This message carries %n OpenPGP public key(s). A key arriving in a message proves nothing about who sent it: anyone can attach any key, including one they made for the name on the From line.</source>
        <translation>
            <numerusform>Ce message contient %n clé publique OpenPGP. Une clé arrivant dans un message ne prouve rien sur son expéditeur : n&apos;importe qui peut joindre n&apos;importe quelle clé, y compris une clé créée pour le nom sur la ligne De.</numerusform>
            <numerusform>Ce message contient %n clés publiques OpenPGP. Une clé arrivant dans un message ne prouve rien sur son expéditeur : n&apos;importe qui peut joindre n&apos;importe quelle clé, y compris une clé créée pour le nom sur la ligne De.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2617"/>
        <source>This message carries %n signature file(s) that are not part of its own signed structure. Opening the message does not check them; they sign something else.</source>
        <translation>
            <numerusform>Ce message contient %n fichier de signature qui ne fait pas partie de sa propre structure signée. L&apos;ouverture du message ne le vérifie pas ; il signe autre chose.</numerusform>
            <numerusform>Ce message contient %n fichiers de signature qui ne font pas partie de sa propre structure signée. L&apos;ouverture du message ne les vérifie pas ; ils signent autre chose.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2629"/>
        <source>This message carries a Bcc header naming %n recipient(s). Anyone who received it can see who was blind-copied.</source>
        <translation>
            <numerusform>Ce message comporte un en-tête Cci nommant %n destinataire. Toute personne qui l&apos;a reçu peut voir qui a été mis en copie cachée.</numerusform>
            <numerusform>Ce message comporte un en-tête Cci nommant %n destinataires. Toute personne qui l&apos;a reçu peut voir qui a été mis en copie cachée.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2664"/>
        <source>%n part(s) of this message would go out without the signature covering them.</source>
        <translation>
            <numerusform>%n partie de ce message serait envoyée sans être couverte par la signature.</numerusform>
            <numerusform>%n parties de ce message seraient envoyées sans être couvertes par la signature.</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2691"/>
        <source>Not encrypted</source>
        <translation>Non chiffré</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2692"/>
        <source>The message this answers or forwards was encrypted, but this one is not. Encrypt it first (Operations menu).</source>
        <translation>Le message auquel celui-ci répond ou qu&apos;il transfère était chiffré, mais celui-ci ne l&apos;est pas. Chiffrez-le d&apos;abord (menu Opérations).</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2701"/>
        <source>Blind recipients may be identifiable</source>
        <translation>Les destinataires en copie cachée peuvent être identifiés</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2702"/>
        <source>This message is encrypted and has %n blind recipient(s). An encrypted message lists the key ID of every key it was encrypted to, and every recipient can read that list. If a blind recipient&apos;s key was used, everyone who receives the message can tell they got it.</source>
        <translation>
            <numerusform>Ce message est chiffré et comporte %n destinataire en copie cachée. Un message chiffré énumère l&apos;identifiant de clé de chaque clé utilisée pour le chiffrement, et chaque destinataire peut lire cette liste. Si la clé d&apos;un destinataire en copie cachée a été utilisée, tous ceux qui reçoivent le message peuvent voir qu&apos;il l&apos;a reçu.</numerusform>
            <numerusform>Ce message est chiffré et comporte %n destinataires en copie cachée. Un message chiffré énumère l&apos;identifiant de clé de chaque clé utilisée pour le chiffrement, et chaque destinataire peut lire cette liste. Si la clé d&apos;un destinataire en copie cachée a été utilisée, tous ceux qui reçoivent le message peuvent voir qu&apos;il l&apos;a reçu.</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2711"/>
        <source>%n blind recipient(s) will receive this message without appearing anywhere in it.</source>
        <translation>
            <numerusform>%n destinataire en copie cachée recevra ce message sans apparaître nulle part dans celui-ci.</numerusform>
            <numerusform>%n destinataires en copie cachée recevront ce message sans apparaître nulle part dans celui-ci.</numerusform>
        </translation>
    </message>
    <message>
        <source>%1 part(s) of this message sit outside the signature. They arrived unauthenticated and could have been added or changed by anyone in the path.</source>
        <translation type="vanished">%1 partie(s) de ce message se trouvent en dehors de la signature. Elles sont arrivées non authentifiées et ont pu être ajoutées ou modifiées par n&apos;importe qui en cours de route.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2574"/>
        <source>Signature covers the encrypted data only</source>
        <translation>La signature ne couvre que les données chiffrées</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2575"/>
        <source>This signature was made over the encrypted block, not over the message inside it. It shows who sent the ciphertext along; it does not say who wrote what you are reading, and anyone could have signed a copy of this same block.</source>
        <translation>Cette signature a été apposée sur le bloc chiffré, pas sur le message qu&apos;il contient. Elle indique qui a envoyé le texte chiffré ; elle ne dit pas qui a écrit ce que vous lisez, et n&apos;importe qui aurait pu signer une copie de ce même bloc.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2606"/>
        <source>Public key attached</source>
        <translation>Clé publique jointe</translation>
    </message>
    <message>
        <source>This message carries %1 OpenPGP public key(s). A key arriving in a message proves nothing about who sent it: anyone can attach any key, including one they made for the name on the From line.</source>
        <translation type="vanished">Ce message contient %1 clé(s) publique(s) OpenPGP. Une clé arrivant dans un message ne prouve rien sur son expéditeur : n&apos;importe qui peut joindre n&apos;importe quelle clé, y compris une clé créée pour le nom sur la ligne De.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2616"/>
        <source>Detached signature attached</source>
        <translation>Signature détachée jointe</translation>
    </message>
    <message>
        <source>This message carries %1 signature file(s) that are not part of its own signed structure. Opening the message does not check them; they sign something else.</source>
        <translation type="vanished">Ce message contient %1 fichier(s) de signature qui ne font pas partie de sa propre structure signée. L&apos;ouverture du message ne les vérifie pas ; ils signent autre chose.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2628"/>
        <source>Blind recipients are visible</source>
        <translation>Les destinataires en copie cachée sont visibles</translation>
    </message>
    <message>
        <source>This message carries a Bcc header naming %1 recipient(s). Anyone who received it can see who was blind-copied.</source>
        <translation type="vanished">Ce message comporte un en-tête Cci nommant %1 destinataire(s). Toute personne qui l&apos;a reçu peut voir qui a été mis en copie cachée.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2646"/>
        <source>Nothing is signed</source>
        <translation>Rien n&apos;est signé</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2647"/>
        <source>This message carries no signature, so the recipient cannot tell that it came from you or that it arrived unchanged.</source>
        <translation>Ce message ne comporte aucune signature, le destinataire ne peut donc pas savoir qu&apos;il provient de vous ni qu&apos;il est arrivé inchangé.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2663"/>
        <source>Some parts are not signed</source>
        <translation>Certaines parties ne sont pas signées</translation>
    </message>
    <message>
        <source>%1 part(s) of this message would go out without the signature covering them.</source>
        <translation type="vanished">La signature ne couvrira pas %1 partie(s) de ce message.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2710"/>
        <source>Blind recipients</source>
        <translation>Destinataires cachés</translation>
    </message>
    <message>
        <source>%1 blind recipient(s) will be included in encryption but will not appear anywhere in the message.</source>
        <translation type="vanished">Le chiffrement inclura %1 destinataire(s) caché(s), invisible(s) dans le message.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2719"/>
        <source>Bcc header present</source>
        <translation>En-tête Cci présent</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2720"/>
        <source>This message carries a Bcc header. Sending it would tell every recipient who was blind-copied.</source>
        <translation>Ce message comporte un en-tête Cci. L&apos;envoyer révélerait à tous les destinataires les noms de ceux qui étaient en copie cachée.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2728"/>
        <source>Recipient may be disguised</source>
        <translation>Destinataire possiblement déguisé</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2729"/>
        <source>The domain in &quot;%1&quot; uses characters that can be made to look like a different address. Check it before sending.</source>
        <translation>Le domaine dans « %1 » utilise des caractères qui peuvent être conçus pour ressembler à une autre adresse. Vérifiez avant d&apos;envoyer.</translation>
    </message>
    <message>
        <source>The domain in &quot;%1&quot; uses characters that can be drawn to look like a different address. Check it before sending.</source>
        <translation type="vanished">Le domaine dans « %1 » utilise des caractères qui peuvent être dessinés pour ressembler à une adresse différente. Vérifiez avant d&apos;envoyer.</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2736"/>
        <source>No recipients</source>
        <translation>Aucun destinataire</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2737"/>
        <source>This message is not addressed to anyone.</source>
        <translation>Ce message n&apos;est adressé à personne.</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="362"/>
        <source>Issued by: %1</source>
        <translation>Émis par : %1</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="363"/>
        <source>Valid for: %1</source>
        <translation>Valide pour : %1</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="364"/>
        <source>NOT valid for %1: it names a different host</source>
        <translation>NON valide pour %1 : il désigne un hôte différent</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="367"/>
        <source>Valid from %1 to %2</source>
        <translation>Valide de %1 à %2</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1260"/>
        <source>Not checked</source>
        <translation>Non vérifié</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1261"/>
        <source>This message could not be read back to check it before sending: it is larger or has more parts than this program reads. Whether it is encrypted, and whether it reveals blind recipients, was not checked.</source>
        <translation>Ce message n&apos;a pas pu être relu pour être vérifié avant l&apos;envoi : il est plus volumineux ou comporte plus de parties que ce programme n&apos;en lit. Le fait qu&apos;il soit chiffré et qu&apos;il révèle ou non des destinataires en copie cachée n&apos;a pas été vérifié.</translation>
    </message>
</context>
</TS>
