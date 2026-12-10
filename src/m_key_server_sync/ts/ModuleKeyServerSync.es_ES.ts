<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="es_ES">
<context>
    <name>KeyServerSettingsPage</name>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="17"/>
        <location filename="../KeyServerSettingsPage.cpp" line="57"/>
        <source>Key Server List</source>
        <translation>Lista de servidores de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="49"/>
        <location filename="../KeyServerSettingsPage.cpp" line="58"/>
        <source>Add a Key Server</source>
        <translation>Añadir un servidor de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="82"/>
        <location filename="../KeyServerSettingsPage.cpp" line="59"/>
        <source>Operations</source>
        <translation>Operaciones</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="60"/>
        <location filename="../KeyServerSettingsPage.cpp" line="61"/>
        <source>Add</source>
        <translation>Añadir</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="88"/>
        <location filename="../KeyServerSettingsPage.cpp" line="62"/>
        <source>Set As Default</source>
        <translation>Establecer como predeterminado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="95"/>
        <location filename="../KeyServerSettingsPage.cpp" line="63"/>
        <source>Test Selected</source>
        <translation>Probar seleccionado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="102"/>
        <location filename="../KeyServerSettingsPage.cpp" line="64"/>
        <source>Delete Selected</source>
        <translation>Eliminar seleccionado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="66"/>
        <source>https://keys.example.org</source>
        <translation>https://keys.example.org</translation>
    </message>
    <message>
        <source>A new key server is tested against the HKP and VKS interfaces before it is added. Searching uses HKP; publishing and refreshing use VKS.</source>
        <translation type="vanished">Un nuevo servidor de claves se prueba contra las interfaces HKP y VKS antes de añadirse. La búsqueda utiliza HKP; la publicación y la actualización utilizan VKS.</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="67"/>
        <source>A new key server is tested against the HKP and VKS interfaces before it is added. Searching uses HKP. Publishing and refreshing always use the default server: over VKS where it offers it, over HKP otherwise.</source>
        <translation>Un nuevo servidor de claves se prueba contra las interfaces HKP y VKS antes de añadirse. La búsqueda utiliza HKP. La publicación y la actualización siempre utilizan el servidor predeterminado: mediante VKS si lo ofrece, mediante HKP en caso contrario.</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>Default</source>
        <translation>Predeterminado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>Address</source>
        <translation>Dirección</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>HKP</source>
        <translation>HKP</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>VKS</source>
        <translation>VKS</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>Status</source>
        <translation>Estado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="75"/>
        <source>Last Tested</source>
        <translation>Última prueba</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="108"/>
        <source>yes</source>
        <translation>Sí</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="109"/>
        <source>no</source>
        <translation>No</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="127"/>
        <source>Verified</source>
        <translation>Verificado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="127"/>
        <source>Unverified</source>
        <translation>No verificado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="136"/>
        <source>never</source>
        <translation>Nunca</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="162"/>
        <source>Invalid Address</source>
        <translation>Dirección no válida</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="163"/>
        <source>&quot;%1&quot; is not a valid key server address.</source>
        <translation>&quot;%1&quot; no es una dirección de servidor de claves válida.</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="173"/>
        <source>Already Listed</source>
        <translation>Ya incluido</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="174"/>
        <source>%1 is already in the key server list.</source>
        <translation>%1 ya está en la lista de servidores de claves.</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="180"/>
        <source>Insecure Key Server Address</source>
        <translation>Dirección de servidor de claves insegura</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="181"/>
        <source>%1 uses plain HTTP, so anyone on the network can see and change what you look up or publish. Add it anyway?</source>
        <translation>%1 usa HTTP sin cifrar, por lo que cualquiera en la red puede ver y modificar lo que busque o publique. ¿Agregarlo de todas formas?</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="229"/>
        <source>No Verified Publishing</source>
        <translation>Sin publicación verificada</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="230"/>
        <source>%1 does not support the VKS interface, so publishing and refreshing will use HKP instead.

Over HKP the server does not confirm your email address, and an uploaded key cannot be removed again.

Use %1 as the default anyway?</source>
        <translation>%1 no admite la interfaz VKS, por lo que la publicación y la actualización utilizarán HKP en su lugar.

Con HKP, el servidor no confirma su dirección de correo electrónico y una clave subida no se puede eliminar nuevamente.

¿Usar %1 como predeterminado de todos modos?</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="291"/>
        <source>Key Server Not Verified</source>
        <translation>Servidor de claves no verificado</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="292"/>
        <source>%1 did not answer as a key server.

%2

It has been added and marked unverified; use Test Selected to try again.</source>
        <translation>%1 no respondió como servidor de claves.

%2

Se ha agregado y se ha marcado como no verificado; use Probar seleccionado para intentarlo de nuevo.</translation>
    </message>
</context>
<context>
    <name>ModuleKeyServerSync</name>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="459"/>
        <source>The following email addresses have status:
</source>
        <translation>Las siguientes direcciones de correo electrónico tienen el estado:
</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="466"/>
        <source>Could not parse status information.</source>
        <translation>No se pudo analizar la información de estado.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="439"/>
        <location filename="../KeyServerSyncModule.cpp" line="477"/>
        <source>Public Key Upload Successful</source>
        <translation>Carga de clave pública exitosa</translation>
    </message>
    <message>
        <source>The public key was successfully uploaded to the key server keys.openpgp.org.
Fingerprint: %1

%2
Please check your email (%3) for further verification from keys.openpgp.org.

Note: For verification, you can find more information here: https://keys.openpgp.org/about</source>
        <translation type="vanished">La clave pública se cargó correctamente en el servidor de claves keys.openpgp.org.
Huella: %1

%2
Por favor, revise su correo electrónico (%3) para obtener la verificación adicional de keys.openpgp.org.

Nota: Para la verificación, puede encontrar más información aquí: https://keys.openpgp.org/about</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="408"/>
        <location filename="../KeyServerSyncModule.cpp" line="430"/>
        <location filename="../KeyServerSyncModule.cpp" line="492"/>
        <source>Key Upload Failed</source>
        <translation>Carga de clave fallida</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="409"/>
        <source>Failed to export the public key before uploading.
Key: %1</source>
        <translation>No se pudo exportar la clave pública antes de cargarla.
Clave: %1</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="478"/>
        <source>The public key was successfully uploaded to the key server %3.
Fingerprint: %1

%2
%3 shows the email addresses in a key only after each one has been confirmed. GpgFrontend does not ask the server to send the confirmation email: request it on the website of %3.</source>
        <translation>La clave pública se cargó correctamente en el servidor de claves %3.
Huella: %1

%2
%3 muestra las direcciones de correo electrónico de una clave solo después de que cada una haya sido confirmada. GpgFrontend no pide al servidor que envíe el correo de confirmación: solicítelo en el sitio web de %3.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="431"/>
        <location filename="../KeyServerSyncModule.cpp" line="493"/>
        <source>Failed to upload public key to the server.
Fingerprint: %1
Error: %2</source>
        <translation>No se pudo cargar la clave pública en el servidor.
Huella: %1
Error: %2</translation>
    </message>
    <message>
        <source>The key server did not return a key.</source>
        <translation type="vanished">El servidor de claves no devolvió una clave.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="161"/>
        <source>Publish Without Verification?</source>
        <translation>¿Publicar sin verificación?</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="162"/>
        <source>%1 does not support verified publishing (VKS), so the key would be uploaded over HKP instead.

The server will not confirm your email address, and the upload cannot be undone: HKP key servers do not allow keys to be removed.

Publish to %1 anyway?</source>
        <translation>%1 no admite la publicación verificada (VKS), por lo que la clave se cargaría a través de HKP.

El servidor no confirmará su dirección de correo electrónico y la carga no se puede deshacer: los servidores de claves HKP no permiten eliminar claves.

¿Publicar en %1 de todos modos?</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="242"/>
        <source>%1: the public key could not be exported</source>
        <translation>%1: no se pudo exportar la clave pública</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="283"/>
        <source>Key Refresh Stopped</source>
        <translation>Actualización de claves detenida</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="284"/>
        <source>Key Publishing Stopped</source>
        <translation>Publicación de claves detenida</translation>
    </message>
    <message>
        <source>the key server also sent %1 key(s) that were not asked for; they were not imported</source>
        <translation type="vanished">el servidor de claves también envió %1 clave(s) que no se habían solicitado; no se importaron</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="312"/>
        <source>the fetched keys could not be imported: the key database is no longer available</source>
        <translation>no se pudieron importar las claves obtenidas: la base de datos de claves ya no está disponible</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="320"/>
        <source>Key Refresh Finished</source>
        <translation>Actualización de claves completada</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="324"/>
        <source>Key Publishing Finished</source>
        <translation>Publicación de claves completada</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="347"/>
        <source>A key server operation is already running. Try again when it has finished.</source>
        <translation>Ya se está ejecutando una operación con el servidor de claves. Inténtelo de nuevo cuando haya terminado.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="392"/>
        <source>Key Servers</source>
        <translation>Servidores de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="393"/>
        <source>keyserver,key server,hkp,vks,publish,search</source>
        <translation>keyserver,key server,hkp,vks,publish,search,servidor de claves,publicar,buscar</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="440"/>
        <source>The public key was uploaded to the key server %2 over HKP.
Fingerprint: %1</source>
        <translation>La clave pública se cargó en el servidor de claves %2 a través de HKP.
Huella: %1</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="520"/>
        <location filename="../KeyServerSyncModule.cpp" line="527"/>
        <location filename="../KeyServerSyncModule.cpp" line="538"/>
        <source>Key Update Failed</source>
        <translation>Actualización de clave fallida</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="521"/>
        <source>%1 did not return the requested key, so nothing was imported.
Key ID: %2</source>
        <translation>%1 no devolvió la clave solicitada, por lo que no se importó nada.
ID de clave: %2</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="528"/>
        <source>The public key was fetched but could not be imported, because its key database is no longer available.
Key ID: %1</source>
        <translation>La clave pública se obtuvo, pero no se pudo importar porque su base de datos de claves ya no está disponible.
ID de clave: %1</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="539"/>
        <source>Failed to retrieve public key from %3.
Key ID: %1
Error: %2</source>
        <translation>No se pudo recuperar la clave pública de %3.
ID de clave: %1
Error: %2</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="582"/>
        <source>Upload the public key to the key server used for syncing</source>
        <translation>Subir la clave pública al servidor de claves usado para la sincronización</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="594"/>
        <source>Import the latest copy of the public key from the key server</source>
        <translation>Importar la copia más reciente de la clave pública desde el servidor de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="606"/>
        <source>Check Publication Status</source>
        <translation>Comprobar estado de publicación</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="607"/>
        <source>Ask the key server whether it has this public key</source>
        <translation>Preguntar al servidor de claves si tiene esta clave pública</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="676"/>
        <source>Publication Status</source>
        <translation>Estado de publicación</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="681"/>
        <source>The public key has been published on %1.</source>
        <translation>La clave pública se ha publicado en %1.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="686"/>
        <source>The public key is not published on %1.</source>
        <translation>La clave pública no está publicada en %1.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="690"/>
        <source>Could not ask %1 about this key.

%2</source>
        <translation>No se pudo consultar a %1 sobre esta clave.

%2</translation>
    </message>
    <message>
        <source>Failed to retrieve public key from the server.
Key ID: %1
Error: %2</source>
        <translation type="vanished">No se pudo recuperar la clave pública del servidor.
ID de clave: %1
Error: %2</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="346"/>
        <location filename="../KeyServerSyncModule.cpp" line="377"/>
        <location filename="../KeyServerSyncModule.cpp" line="618"/>
        <source>Key Server</source>
        <translation>Servidor de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="619"/>
        <source>Import public keys from a trusted key server.</source>
        <translation>Importar claves públicas desde un servidor de claves de confianza.</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="583"/>
        <location filename="../KeyServerSyncModule.cpp" line="596"/>
        <location filename="../KeyServerSyncModule.cpp" line="608"/>
        <source>Key Server Operations</source>
        <translation>Operaciones del servidor de claves</translation>
    </message>
    <message numerus="yes">
        <location filename="../KeyServerSyncModule.cpp" line="309"/>
        <source>the key server also sent %n key(s) that were not asked for; they were not imported</source>
        <translation>
            <numerusform>el servidor de claves también envió %n clave que no se solicitó; no se importó</numerusform>
            <numerusform>el servidor de claves también envió %n claves que no se solicitaron; no se importaron</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="581"/>
        <source>Publish Public Key to Key Server</source>
        <translation>Publicar clave pública en el servidor de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="593"/>
        <source>Refresh Public Key From Key Server</source>
        <translation>Actualizar clave pública desde el servidor de claves</translation>
    </message>
    <message>
        <location filename="../KeyServerProbe.cpp" line="246"/>
        <source>The server could not be reached.</source>
        <translation>No se pudo contactar con el servidor.</translation>
    </message>
    <message>
        <location filename="../KeyServerProbe.cpp" line="247"/>
        <source>The server responded, but not as a key server: it supports neither the HKP nor the VKS interface.</source>
        <translation>El servidor respondió, pero no como un servidor de claves: no admite ni la interfaz HKP ni la VKS.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="46"/>
        <source>Failed:</source>
        <translation>Error:</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="81"/>
        <source>The key server does not have this key.</source>
        <translation>El servidor de claves no tiene esta clave.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="90"/>
        <source>%1 of %2 keys were fetched from the key server.</source>
        <translation>Se recuperaron %1 de %2 claves del servidor de claves.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="99"/>
        <source>%1 of %2 keys were published to the key server %3.</source>
        <translation>Se publicaron %1 de %2 claves en el servidor de claves %3.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="108"/>
        <source>The key databases were changed while this was running, so it was stopped after %1 of %2 keys. Nothing fetched was imported. Please start it again.</source>
        <translation>Las bases de datos de claves cambiaron mientras se ejecutaba, por lo que se detuvo tras %1 de %2 claves. No se importó nada de lo obtenido. Inícielo de nuevo.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="126"/>
        <source>The key server&apos;s reply was not a key.</source>
        <translation>La respuesta del servidor de claves no era una clave.</translation>
    </message>
    <message>
        <location filename="../VKSInterface.cpp" line="144"/>
        <source>The key server sent a reply that could not be read.</source>
        <translation>El servidor de claves envió una respuesta que no se pudo leer.</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="66"/>
        <source>Unknown (%1)</source>
        <translation>Desconocido (%1)</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="92"/>
        <source>%1 bits</source>
        <translation>%1 bits</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="98"/>
        <source>Revoked</source>
        <translation>Revocada</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="99"/>
        <source>Disabled</source>
        <translation>Deshabilitada</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="100"/>
        <source>Expired</source>
        <translation>Expirada</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="102"/>
        <source>Valid</source>
        <translation>Válida</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="103"/>
        <source>, </source>
        <translation>, </translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="224"/>
        <location filename="../PKSInterface.cpp" line="266"/>
        <location filename="../VKSInterface.cpp" line="124"/>
        <source>The key server&apos;s reply was too large.</source>
        <translation>La respuesta del servidor de claves era demasiado grande.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="110"/>
        <source>%1 has this public key. It shows the email addresses in a key only after each one has been confirmed, so whether the key can be found by its addresses is not known here.</source>
        <translation>%1 tiene esta clave pública. Solo muestra las direcciones de correo de una clave cuando cada una se ha confirmado, así que aquí no se sabe si la clave se puede encontrar por sus direcciones.</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="113"/>
        <source>%1 has this public key, but none of its email addresses has been confirmed there, so the key cannot be found by an address.</source>
        <translation>%1 tiene esta clave pública, pero ninguna de sus direcciones de correo se ha confirmado allí, por lo que la clave no se puede encontrar por una dirección.</translation>
    </message>
    <message numerus="yes">
        <location filename="../KeyServerBatchLogic.cpp" line="121"/>
        <source>%1 has this public key with %n confirmed email address(es), by which the key can be found.</source>
        <translation>
            <numerusform>%1 tiene esta clave pública con %n dirección de correo confirmada, por la que se puede encontrar la clave.</numerusform>
            <numerusform>%1 tiene esta clave pública con %n direcciones de correo confirmadas, por las que se puede encontrar la clave.</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>SearchKeyDialog</name>
    <message>
        <location filename="../SearchKeyDialog.ui" line="14"/>
        <source>Search Keys</source>
        <translation>Buscar claves</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="36"/>
        <source>Key Server</source>
        <translation>Servidor de claves</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="56"/>
        <source>Search Type</source>
        <translation>Tipo de búsqueda</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="66"/>
        <source>Search Value</source>
        <translation>Valor de búsqueda</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="85"/>
        <source>Search</source>
        <translation>Buscar</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="105"/>
        <source>Tips: double click to import the selected key.</source>
        <translation>Consejo: haga doble clic para importar la clave seleccionada.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="110"/>
        <source>Key ID</source>
        <translation>ID de clave</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="110"/>
        <source>UID</source>
        <translation>UID</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="110"/>
        <source>Creation Date</source>
        <translation>Fecha de creación</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="111"/>
        <source>Expiration Date</source>
        <translation>Fecha de expiración</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="111"/>
        <source>Algorithm</source>
        <translation>Algoritmo</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="111"/>
        <source>Key Size</source>
        <translation>Tamaño de la clave</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="112"/>
        <source>Status</source>
        <translation>Estado</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="115"/>
        <source>By Key ID</source>
        <translation>Por ID de clave</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="116"/>
        <source>By Email</source>
        <translation>Por correo electrónico</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="117"/>
        <source>By Fingerprint</source>
        <translation>Por huella</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="120"/>
        <source>Enter a value, then press Enter or Search</source>
        <translation>Ingrese un valor, luego presione Enter o Buscar</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="163"/>
        <source>Search value is empty.</source>
        <translation>El valor de búsqueda está vacío.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="179"/>
        <source>Key server URL is empty.</source>
        <translation>La URL del servidor de claves está vacía.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="188"/>
        <source>Invalid key server URL format.</source>
        <translation>Formato de URL del servidor de claves no válido.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="201"/>
        <source>Invalid email format.</source>
        <translation>Formato de correo electrónico no válido.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="216"/>
        <source>Invalid fingerprint format. It should be a hex string of length 16, 40 or 64.</source>
        <translation>Formato de huella no válido. Debe ser una cadena hexadecimal de 16, 40 o 64 caracteres.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="384"/>
        <source>The key server did not return the key that was picked, or it can only be named by a short key ID. Nothing was imported.</source>
        <translation>El servidor de claves no devolvió la clave seleccionada, o solo puede identificarse mediante un ID de clave corto. No se importó nada.</translation>
    </message>
    <message>
        <source>Invalid fingerprint format. It should be a hex string of length 16 or 40.</source>
        <translation type="vanished">Formato de huella no válido. Debe ser una cadena hexadecimal de 16 o 40 caracteres.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="230"/>
        <source>Invalid Key ID format. It should be a hex string of length 8 or 16.</source>
        <translation>Formato de ID de clave no válido. Debe ser una cadena hexadecimal de 8 o 16 caracteres.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="236"/>
        <source>Unknown search type.</source>
        <translation>Tipo de búsqueda desconocido.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="273"/>
        <location filename="../SearchKeyDialog.cpp" line="283"/>
        <source>No keys found matching your search.</source>
        <translation>No se encontraron claves que coincidan con su búsqueda.</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="302"/>
        <source>(no user ID published)</source>
        <translation>(sin ID de usuario publicado)</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="306"/>
        <source>Unknown</source>
        <translation>Desconocido</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="310"/>
        <source>Never</source>
        <translation>Nunca</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="375"/>
        <source>No GPG context is available.</source>
        <translation>No hay contexto GPG disponible.</translation>
    </message>
    <message>
        <location filename="../../../../../SearchKeyDialog.cpp" line="234"/>
        <source>Insecure Key Server Address</source>
        <translation>Dirección de servidor de claves insegura</translation>
    </message>
    <message>
        <location filename="../../../../../SearchKeyDialog.cpp" line="235"/>
        <source>%1 uses plain HTTP, so anyone on the network can see and change what you look up. Search anyway?</source>
        <translation>%1 usa HTTP sin cifrar, así que cualquiera en la red puede ver y cambiar lo que buscas. ¿Buscar de todos modos?</translation>
    </message>
</context>
</TS>
