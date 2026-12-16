<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN">
<context>
    <name>EMailAccountProbe</name>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="145"/>
        <source>Could not connect, and the reason is not known.</source>
        <translation>无法连接，原因未知。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="153"/>
        <source>Check the user name and password.</source>
        <translation>请检查用户名和密码。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="156"/>
        <source>Check the server address for a typo.</source>
        <translation>请检查服务器地址是否有拼写错误。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="160"/>
        <source>The address resolves but nothing answered. Check the connection type, and whether the server is reachable from here.</source>
        <translation>地址解析成功，但无响应。请检查连接类型，以及服务器是否可从此处访问。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="166"/>
        <source>The server&apos;s certificate is not signed by an authority this computer trusts. If you run this server yourself, you can choose to trust its certificate.</source>
        <translation>服务器的证书不是由这台计算机信任的机构签发的。如果您自己运行此服务器，可以选择信任其证书。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="172"/>
        <source>The server&apos;s certificate is expired or not yet valid. Check the clock on both machines before anything else.</source>
        <translation>服务器的证书已过期或尚未生效。请先检查两台机器上的时钟。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="177"/>
        <source>The server&apos;s certificate is for a different host. Check the server address.</source>
        <translation>服务器的证书对应的是另一台主机。请检查服务器地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="182"/>
        <source>The server would not start an encrypted session. Nothing was sent to it.</source>
        <translation>服务器拒绝建立加密会话。未向其发送任何内容。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="186"/>
        <source>The encrypted connection could not be established.</source>
        <translation>无法建立加密连接。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="189"/>
        <source>The server stopped answering. Try again.</source>
        <translation>服务器不再响应。请重试。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="192"/>
        <source>This is a fault in GpgFrontend rather than in the server.</source>
        <translation>这是 GpgFrontend 的故障，而非服务器的问题。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="201"/>
        <source>This may be temporary. Try again.</source>
        <translation>这可能是暂时性的。请重试。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="226"/>
        <source>This server presented a certificate that no authority vouches for. That is normal for a server you run yourself, and it is also what an interception looks like.

%1
SHA-256: %2

Trust this exact certificate for this account? Any other certificate, including a later replacement of this one, will still be refused.</source>
        <translation>此服务器出示了一份没有权威机构为其担保的证书。对于您自己运行的服务器，这很正常；但这也正是中间人截获时的样子。

%1
SHA-256: %2

是否为此账户信任这一确切证书？任何其他证书，包括该证书之后的替换证书，仍将被拒绝。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="232"/>
        <source>(no certificate details)</source>
        <translation>（无证书详细信息）</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="235"/>
        <source>Trust This Certificate?</source>
        <translation>信任此证书？</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="338"/>
        <source>Connected successfully.</source>
        <translation>连接成功。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="341"/>
        <source>Stopped.</source>
        <translation>已停止。</translation>
    </message>
    <message>
        <location filename="../EMailAccountProbe.cpp" line="157"/>
        <source>The server does not offer signing in with a password, so none was sent. Check whether the provider has a different server for mail programs.</source>
        <translation>服务器不提供密码登录，因此未发送任何密码。请检查服务商是否为邮件程序提供了其他服务器。</translation>
    </message>
</context>
<context>
    <name>EMailAccountSettingsPage</name>
    <message>
        <location filename="../EMailAccountForm.cpp" line="39"/>
        <source>TLS (recommended)</source>
        <translation>TLS（推荐）</translation>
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
        <translation>无（仅本机）</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="78"/>
        <source>No server set</source>
        <translation>未设置服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="85"/>
        <source>TLS</source>
        <translation>TLS</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="92"/>
        <source>No encryption</source>
        <translation>不加密</translation>
    </message>
    <message>
        <location filename="../EMailAccountForm.cpp" line="96"/>
        <source>%1 · %2 · port %3</source>
        <translation>%1 · %2 · 端口 %3</translation>
    </message>
    <message>
        <source>Identity</source>
        <translation type="vanished">身份</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="255"/>
        <source>Optional</source>
        <translation>可选</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="365"/>
        <source>Display name</source>
        <translation>显示名称</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="366"/>
        <source>Email address</source>
        <translation>电子邮件地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="267"/>
        <source>Reply-To</source>
        <translation>回复地址</translation>
    </message>
    <message>
        <source>Receiving (IMAP)</source>
        <translation type="vanished">接收（IMAP）</translation>
    </message>
    <message>
        <source>Sending (SMTP)</source>
        <translation type="vanished">发送（SMTP）</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="164"/>
        <source>Use this account to receive</source>
        <translation>使用此账户接收</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="164"/>
        <source>Use this account to send</source>
        <translation>使用此账户发送</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="186"/>
        <source>Server</source>
        <translation>服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="187"/>
        <source>Connection</source>
        <translation>连接</translation>
    </message>
    <message>
        <source>Username</source>
        <translation type="vanished">用户名</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="221"/>
        <source>Test Connection</source>
        <translation>测试连接</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="265"/>
        <source>Discovered automatically</source>
        <translation>自动发现</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="270"/>
        <source>Sent folder</source>
        <translation>已发送文件夹</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="222"/>
        <source>Stop</source>
        <translation>停止</translation>
    </message>
    <message>
        <source>Add</source>
        <translation type="vanished">添加</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="684"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="668"/>
        <source>Set as Default</source>
        <translation>设为默认</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="670"/>
        <source>The account offered first when sending, and the one used when nothing else is chosen.</source>
        <translation>发送时首选账户，未选择其他账户时使用的账户。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="106"/>
        <source>No mail accounts yet</source>
        <translation>尚无邮件账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="112"/>
        <source>An account is needed only to fetch and send messages. Everything else in GpgFrontend works without one.</source>
        <translation>仅当获取和发送消息时才需要账户。GpgFrontend 中的其他一切功能均无需账户即可使用。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="117"/>
        <source>Add an Account</source>
        <translation>添加账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="367"/>
        <source>Password</source>
        <translation>密码</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="333"/>
        <source>Leave blank to keep the stored one</source>
        <translation>留空以保留已存储的密码</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="145"/>
        <source>Add Account...</source>
        <translation>添加账户...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="192"/>
        <source>Not tested</source>
        <translation>未测试</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="212"/>
        <source>Servers</source>
        <translation>服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="259"/>
        <source>Empty: send without signing in</source>
        <translation>留空：发送时不登录</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="268"/>
        <source>Incoming user name</source>
        <translation>接收用户名</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="269"/>
        <source>Outgoing user name</source>
        <translation>发送用户名</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="292"/>
        <source>Advanced</source>
        <translation>高级</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="324"/>
        <source>Account</source>
        <translation>账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="372"/>
        <source>Signing in through a provider&apos;s own web page (OAuth2) is not supported yet. If your provider requires it, create an app-specific password and use that here.</source>
        <translation>尚不支持通过提供商自己的网页（OAuth2）登录。如果您的提供商要求这样做，请创建应用专用密码并在此处使用。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="454"/>
        <source>Mail Accounts Not Saved</source>
        <translation>邮件账户未保存</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="456"/>
        <source>These accounts were set up by a newer version of GpgFrontend, so this version did not read them and has not changed them.

Your accounts are still there. Use the newer version to edit them.</source>
        <translation>这些账户是由更高版本的 GpgFrontend 设置的，因此此版本未读取它们，也未更改它们。

您的账户仍然存在。请使用更高版本来编辑它们。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="460"/>
        <source>The stored mail accounts could not be read, so this version has not changed them.

Nothing has been lost. If this keeps happening, the stored list may need to be removed by hand.</source>
        <translation>无法读取存储的邮件账户，因此此版本未更改它们。

没有丢失任何内容。如果这种情况持续发生，可能需要手动删除存储的列表。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="511"/>
        <location filename="../EMailAccountSettingsPage.cpp" line="519"/>
        <source>Untitled account</source>
        <translation>未命名账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="521"/>
        <source>%1 (default)</source>
        <translation>%1（默认）</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="580"/>
        <source>Disabled: not offered for sending or fetching until it is enabled again.</source>
        <translation>已禁用：在重新启用之前，不会用于发送或接收。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="622"/>
        <source>Remove Account</source>
        <translation>删除账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="623"/>
        <source>Remove %1?

Its stored password is forgotten as well. This cannot be undone once you press OK in this dialog.</source>
        <translation>删除 %1？

其存储的密码也会被遗忘。一旦在此对话框中按下“确定”，此操作将无法撤销。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="680"/>
        <source>Disable</source>
        <translation>禁用</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="680"/>
        <source>Enable</source>
        <translation>启用</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="804"/>
        <source>This account needs an e-mail address.</source>
        <translation>此账户需要一个电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="807"/>
        <source>&quot;%1&quot; does not look like an e-mail address.</source>
        <translation>“%1”看起来不像电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="811"/>
        <source>Receiving is turned on but no server is set.</source>
        <translation>已开启接收，但未设置服务器。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="814"/>
        <source>Sending is turned on but no server is set.</source>
        <translation>已开启发送，但未设置服务器。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="818"/>
        <source>Turn on receiving, sending, or both. An account that does neither cannot be used.</source>
        <translation>请开启接收、发送或两者。两者都不开启的账户无法使用。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="823"/>
        <source>Another account already uses this address. They cannot be told apart wherever accounts are offered.</source>
        <translation>另一个账户已在使用此地址。无论在何处提供账户，都无法区分它们。</translation>
    </message>
    <message>
        <source>Another account already uses this address. They cannot be told apart where accounts are offered.</source>
        <translation type="vanished">另一个账户已在使用此地址。在提供账户选择时无法区分它们。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="845"/>
        <source>Port %1</source>
        <translation>端口 %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1068"/>
        <source>Receiving server</source>
        <translation>接收服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1068"/>
        <source>Sending server</source>
        <translation>发送服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1070"/>
        <source>Trusting one certificate: %1 &amp;nbsp; &lt;a href=&quot;forget&quot;&gt;Stop trusting it&lt;/a&gt;</source>
        <translation>信任一个证书：%1 &amp;nbsp; &lt;a href=&quot;forget&quot;&gt;停止信任它&lt;/a&gt;</translation>
    </message>
    <message>
        <source>Check the user name and password.</source>
        <translation type="vanished">请检查用户名和密码。</translation>
    </message>
    <message>
        <source>Check the server address for a typo.</source>
        <translation type="vanished">请检查服务器地址是否有拼写错误。</translation>
    </message>
    <message>
        <source>The address resolves but nothing answered. Check the connection type, and whether the server is reachable from here.</source>
        <translation type="vanished">地址解析成功，但无响应。请检查连接类型，以及服务器是否可从此处访问。</translation>
    </message>
    <message>
        <source>The server&apos;s certificate is not signed by an authority this computer trusts. If you run this server yourself, you can choose to trust its certificate.</source>
        <translation type="vanished">服务器的证书不是由这台计算机信任的机构签发的。如果您自己运行此服务器，可以选择信任其证书。</translation>
    </message>
    <message>
        <source>The server&apos;s certificate is expired or not yet valid. Check the clock on both machines before anything else.</source>
        <translation type="vanished">服务器的证书已过期或尚未生效。请先检查两台机器上的时钟。</translation>
    </message>
    <message>
        <source>The server&apos;s certificate is for a different host. Check the server address.</source>
        <translation type="vanished">服务器的证书对应的是另一台主机。请检查服务器地址。</translation>
    </message>
    <message>
        <source>The server would not start an encrypted session. Nothing was sent to it.</source>
        <translation type="vanished">服务器拒绝建立加密会话。未向其发送任何内容。</translation>
    </message>
    <message>
        <source>The encrypted connection could not be established.</source>
        <translation type="vanished">无法建立加密连接。</translation>
    </message>
    <message>
        <source>The server stopped answering. Try again.</source>
        <translation type="vanished">服务器不再响应。请重试。</translation>
    </message>
    <message>
        <source>This is a fault in GpgFrontend rather than in the server.</source>
        <translation type="vanished">这是 GpgFrontend 的故障，而非服务器的问题。</translation>
    </message>
    <message>
        <source>This may be temporary. Try again.</source>
        <translation type="vanished">这可能是暂时性的。请重试。</translation>
    </message>
    <message>
        <source>This server presented a certificate that no authority vouches for. That is normal for a server you run yourself, and it is also what an interception looks like.

%1
SHA-256: %2

Trust this exact certificate for this account? Any other certificate, including a later replacement of this one, will still be refused.</source>
        <translation type="vanished">此服务器出示了一份没有权威机构为其担保的证书。对于您自己运行的服务器，这很正常；但这也正是中间人截获时的样子。

%1
SHA-256: %2

是否为此账户信任这一确切证书？任何其他证书，包括该证书之后的替换证书，仍将被拒绝。</translation>
    </message>
    <message>
        <source>(no certificate details)</source>
        <translation type="vanished">（无证书详细信息）</translation>
    </message>
    <message>
        <source>Trust This Certificate?</source>
        <translation type="vanished">信任此证书？</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1032"/>
        <source>Certificate trusted for this account. Test again to confirm.</source>
        <translation>此证书已被该账户信任。请再次测试以确认。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="972"/>
        <source>Enter a server address first.</source>
        <translation>请先输入服务器地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="583"/>
        <source>Default account</source>
        <translation>默认账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="976"/>
        <source>Enter a password first.</source>
        <translation>请先输入密码。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="979"/>
        <source>Testing...</source>
        <translation>正在测试...</translation>
    </message>
    <message>
        <source>Stopped.</source>
        <translation type="vanished">已停止。</translation>
    </message>
    <message>
        <source>Connected successfully.</source>
        <translation type="vanished">连接成功。</translation>
    </message>
    <message>
        <source>Could not connect, and the reason is not known.</source>
        <translation type="vanished">无法连接，原因未知。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="347"/>
        <source>Choose...</source>
        <translation>选择...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="349"/>
        <source>Choose the key that signs mail sent from this account.</source>
        <translation>选择用于签名此账户所发邮件的密钥。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="350"/>
        <source>Clear</source>
        <translation>清除</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="368"/>
        <source>Signing key</source>
        <translation>签名密钥</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1100"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1114"/>
        <source>%1 (not in this key database)</source>
        <translation>%1 (不在此密钥数据库中)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1117"/>
        <source>%1 (subkey %2)</source>
        <translation>%1 (子密钥 %2)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1119"/>
        <source>%1 (%2)</source>
        <translation>%1 (%2)</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="506"/>
        <source>Password Not Saved</source>
        <translation>密码未保存</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="507"/>
        <source>The password for %1 could not be stored, so the account cannot sign in. Enter it again in Settings, under Mail Accounts.</source>
        <translation>无法保存 %1 的密码，因此该账户无法登录。请在“设置”的“邮件账户”中重新输入。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="845"/>
        <source>Sending signs in with a user name, and a password is never sent without encryption. Choose TLS or STARTTLS, or clear the user name to send without signing in.</source>
        <translation>发送时会用用户名登录，而密码绝不会在未加密的情况下发送。请选择 TLS 或 STARTTLS，或清空用户名以不登录发送。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1252"/>
        <location filename="../EMailAccountSettingsPage.cpp" line="1311"/>
        <source>No address yet</source>
        <translation>尚无地址</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailAccountSettingsPage.cpp" line="1256"/>
        <source>Also sends as %n other address(es).</source>
        <translation>
            <numerusform>还会以另外 %n 个地址发送。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1266"/>
        <source>%1: key not usable: %2</source>
        <translation>%1：密钥不可用：%2</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1311"/>
        <source>%1 (main)</source>
        <translation>%1（主）</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1313"/>
        <source>Its own key</source>
        <translation>其自身密钥</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1316"/>
        <source>The account&apos;s key</source>
        <translation>账户密钥</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1333"/>
        <source>Addresses</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1340"/>
        <source>Addresses of %1</source>
        <translation>%1 的地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1345"/>
        <source>The addresses this account sends as, its own first. The From field of a message offers them all, each signing with the key shown. Double-click an address to edit it.</source>
        <translation>此账户用于发送的地址，其自身地址排在首位。邮件的“发件人”字段会提供所有这些地址，每个地址都使用所显示的密钥签名。双击地址即可编辑。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1359"/>
        <source>Address</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1359"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1359"/>
        <source>Signs with</source>
        <translation>签名密钥</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1385"/>
        <source>Add Address...</source>
        <translation>添加地址...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1390"/>
        <source>More actions for the selected address</source>
        <translation>所选地址的更多操作</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1471"/>
        <source>Edit...</source>
        <translation>编辑...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1472"/>
        <source>Signing Key...</source>
        <translation>签名密钥...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1475"/>
        <source>Clear Signing Key</source>
        <translation>清除签名密钥</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1494"/>
        <source>Enter an address such as name@example.org.</source>
        <translation>请输入地址，例如 name@example.org。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1497"/>
        <source>This is the account&apos;s own address.</source>
        <translation>这是账户自身的地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1501"/>
        <source>This account already sends as this address.</source>
        <translation>此账户已使用该地址发送。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1508"/>
        <source>The account %1 already sends as this address.</source>
        <translation>账户 %1 已使用该地址发送。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1529"/>
        <source>Add Address</source>
        <translation>添加地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1529"/>
        <source>Edit Address</source>
        <translation>编辑地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1535"/>
        <source>Edit this address</source>
        <translation>编辑此地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1536"/>
        <source>A name left empty is the account&apos;s display name.</source>
        <translation>名称留空时，将使用账户的显示名称。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1538"/>
        <source>Add an address</source>
        <translation>添加地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1540"/>
        <source>Another address this account sends as. The From field of a message offers it.</source>
        <translation>此账户用于发送的另一个地址。撰写邮件时，“发件人”字段会提供该地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1543"/>
        <source>Change the account&apos;s address</source>
        <translation>更改账户的地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1545"/>
        <source>The address this account sends as first. It goes by the account&apos;s display name.</source>
        <translation>此账户的首选发送地址。它使用账户的显示名称。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1561"/>
        <source>Email address:</source>
        <translation>电子邮件地址：</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1566"/>
        <source>The account&apos;s display name</source>
        <translation>账户的显示名称</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1570"/>
        <source>Display name:</source>
        <translation>显示名称：</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="1586"/>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="133"/>
        <source>%1, key not usable: %2</source>
        <translation>%1，密钥不可用：%2</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="409"/>
        <source>Unchanged if left blank</source>
        <translation>留空则保持不变</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="427"/>
        <source>Addresses...</source>
        <translation>地址...</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="429"/>
        <source>The addresses this account sends as and the keys they sign with.</source>
        <translation>此账户用于发送的地址及其签名所用的密钥。</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="444"/>
        <source>Also encrypt to my own key</source>
        <translation>同时加密到我的密钥</translation>
    </message>
    <message>
        <location filename="../EMailAccountSettingsPage.cpp" line="446"/>
        <source>So you can read what you sent and your drafts.</source>
        <translation>这样您就能读取您发送的内容和草稿。</translation>
    </message>
</context>
<context>
    <name>EMailAccountWizard</name>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="134"/>
        <source>Add Account</source>
        <translation>添加账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <source>Account</source>
        <translation>账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <source>Check</source>
        <translation>检查</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="142"/>
        <source>Add Mail Account</source>
        <translation>添加邮件账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="187"/>
        <source>Your Account</source>
        <translation>您的账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="196"/>
        <source>for example: Alice Liddell</source>
        <translation>例如：Alice Liddell</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="200"/>
        <source>for example: alice@example.org</source>
        <translation>例如：alice@example.org</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="210"/>
        <source>Your name</source>
        <translation>您的姓名</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="211"/>
        <source>Email address</source>
        <translation>电子邮件地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="213"/>
        <source>Password</source>
        <translation>密码</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="222"/>
        <source>Signing in through a provider&apos;s own web page (OAuth2) is not supported yet. If your provider requires it, create an app-specific password and use that here.</source>
        <translation>尚不支持通过提供商自己的网页（OAuth2）登录。如果您的提供商要求这样做，请创建应用专用密码并在此处使用。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="273"/>
        <source>Looking up the servers for %1...</source>
        <translation>正在查找 %1 的服务器...</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <location filename="../EMailAccountWizard.cpp" line="328"/>
        <source>Servers</source>
        <translation>服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="343"/>
        <source>Send and receive</source>
        <translation>发送和接收</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="344"/>
        <source>Receive only</source>
        <translation>仅接收</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="345"/>
        <source>Send only</source>
        <translation>仅发送</translation>
    </message>
    <message>
        <source>Receiving (IMAP)</source>
        <translation type="vanished">接收（IMAP）</translation>
    </message>
    <message>
        <source>Sending (SMTP)</source>
        <translation type="vanished">发送（SMTP）</translation>
    </message>
    <message>
        <source>Test Connection</source>
        <translation type="vanished">测试连接</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="509"/>
        <source>Stop</source>
        <translation>停止</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="489"/>
        <source>Connection Check</source>
        <translation>连接检查</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="135"/>
        <location filename="../EMailAccountWizard.cpp" line="551"/>
        <source>Review</source>
        <translation>检查</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="188"/>
        <source>GpgFrontend finds the servers from your address.</source>
        <translation>GpgFrontend 会根据您的地址查找服务器。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="292"/>
        <location filename="../EMailAccountWizard.cpp" line="462"/>
        <source>Incoming mail (IMAP)</source>
        <translation>接收邮件（IMAP）</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="292"/>
        <location filename="../EMailAccountWizard.cpp" line="462"/>
        <source>Outgoing mail (SMTP)</source>
        <translation>发送邮件（SMTP）</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="311"/>
        <source>Server address</source>
        <translation>服务器地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="312"/>
        <source>Security</source>
        <translation>安全性</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="329"/>
        <source>Check the servers this account will use.</source>
        <translation>检查此账户将使用的服务器。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="335"/>
        <source>Use this account to</source>
        <translation>使用此账户进行</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="357"/>
        <source>Edit</source>
        <translation>编辑</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="358"/>
        <source>Edit servers</source>
        <translation>编辑服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="360"/>
        <location filename="../EMailAccountWizard.cpp" line="372"/>
        <source>Server settings</source>
        <translation>服务器设置</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="369"/>
        <source>Done</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="370"/>
        <source>Done editing servers</source>
        <translation>完成服务器编辑</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="382"/>
        <source>Incoming (IMAP)</source>
        <translation>接收（IMAP）</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="383"/>
        <source>Outgoing (SMTP)</source>
        <translation>发送（SMTP）</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="385"/>
        <source>Login usernames</source>
        <translation>登录用户名</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="490"/>
        <source>GpgFrontend signs in to each server without sending or changing anything.</source>
        <translation>GpgFrontend 登录每台服务器时不会发送或更改任何内容。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="553"/>
        <source>The account is saved when you press Add Account.</source>
        <translation>按下“添加账户”后，账户即会保存。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="554"/>
        <source>Nothing is saved until you press OK in the Settings window.</source>
        <translation>在设置窗口中按下“确定”之前，不会保存任何内容。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="561"/>
        <source>Use as the default account</source>
        <translation>用作默认账户</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="563"/>
        <source>The account offered first when sending, and the one used when nothing else is chosen.</source>
        <translation>发送时首选账户，未选择其他账户时使用的账户。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="575"/>
        <source>As your only account, this becomes the default one.</source>
        <translation>作为您的唯一账户，它将成为默认账户。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="638"/>
        <source>This does not look like an email address.</source>
        <translation>这看起来不像电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="647"/>
        <source>Another account already uses this address.</source>
        <translation>另一个账户已使用此地址。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="663"/>
        <source>%1 is not in GpgFrontend&apos;s list of providers. To find its mail servers, pressing Continue asks your DNS server about %1.</source>
        <translation>%1 不在 GpgFrontend 的提供商列表中。要查找其邮件服务器，按下“继续”会向您的 DNS 服务器查询 %1。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="677"/>
        <source>%1 usually refuses your normal password here. Create an app password in your %1 account settings and use that.</source>
        <translation>%1 通常不接受你的普通密码。请在 %1 账户设置中创建应用专用密码并使用该密码。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="682"/>
        <source>%1 asks mail programs to sign in through its own web page, which GpgFrontend cannot do yet. Signing in works only if your account allows an app password.</source>
        <translation>%1 要求邮件程序通过其自己的网页登录，GpgFrontend 目前尚无法做到。仅当你的账户允许使用应用专用密码时才能登录。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="767"/>
        <source>Found in DNS for %1, pointing to a server in another domain (%2). Continue only if that is your mail provider.</source>
        <translation>已在 %1 的 DNS 中找到，指向另一个域（%2）中的服务器。仅当那是你的邮件提供商时才继续。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="776"/>
        <source>Partly found in DNS for %1, partly guessed</source>
        <translation>部分在 %1 的 DNS 中找到，部分为推测</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="779"/>
        <source>Found in DNS for %1</source>
        <translation>已在 %1 的 DNS 中找到</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1052"/>
        <source>%1 Added without a working connection.</source>
        <translation>%1 已添加，但连接不可用。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1062"/>
        <source>Not checked.</source>
        <translation>未检查。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="889"/>
        <location filename="../EMailAccountWizard.cpp" line="1038"/>
        <source>Connected</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="790"/>
        <location filename="../EMailAccountWizard.cpp" line="1080"/>
        <source>Incoming</source>
        <translation>接收</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="795"/>
        <location filename="../EMailAccountWizard.cpp" line="1087"/>
        <source>Outgoing</source>
        <translation>发送</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="881"/>
        <source>Waiting</source>
        <translation>等待中</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="893"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="901"/>
        <source>Not verified</source>
        <translation>未验证</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="941"/>
        <source>Checking the servers...</source>
        <translation>正在检查服务器...</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="943"/>
        <source>Everything works. Continue to review the account.</source>
        <translation>一切正常。请继续检查账户。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="947"/>
        <source>The account cannot connect yet. Correct the servers and retry, or add it anyway and fix it later in Settings.</source>
        <translation>该账户目前无法连接。请更正服务器设置后重试，或仍然添加该账户，稍后在设置中修复。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="951"/>
        <source>The check was stopped, so nothing was verified.</source>
        <translation>检查已停止，因此未进行任何验证。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1050"/>
        <source>Could not connect. Added without a working connection.</source>
        <translation>无法连接。已在没有可用连接的情况下添加。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1058"/>
        <source>Not verified: the check was stopped.</source>
        <translation>未验证：检查已停止。</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1072"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="1074"/>
        <source>Address</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="323"/>
        <source>Empty: send without signing in</source>
        <translation>留空：发送时不登录</translation>
    </message>
    <message>
        <source>Server</source>
        <translation type="vanished">服务器</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="508"/>
        <source>Retry</source>
        <translation>重试</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="525"/>
        <source>Add this account anyway and fix the connection later</source>
        <translation>仍然添加此账户，稍后修复连接</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="742"/>
        <source>Entered by you</source>
        <translation>由你输入</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="755"/>
        <source>Built-in settings for %1</source>
        <translation>%1 的内置设置</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="772"/>
        <source>Published by %1 in DNS</source>
        <translation>由 %1 在 DNS 中发布</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="774"/>
        <source>Guessed from %1</source>
        <translation>根据 %1 推测</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="798"/>
        <source>Source</source>
        <translation>来源</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="806"/>
        <source>Port %1</source>
        <translation>端口 %1</translation>
    </message>
    <message>
        <location filename="../EMailAccountWizard.cpp" line="885"/>
        <source>Connecting...</source>
        <translation>正在连接...</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation type="vanished">连接</translation>
    </message>
    <message>
        <location filename="../../../../../EMailAccountWizard.cpp" line="825"/>
        <source>I know %1 and it belongs to my mail provider</source>
        <translation>我认识 %1，它属于我的邮件服务商</translation>
    </message>
</context>
<context>
    <name>EMailFolderNameDialog</name>
    <message>
        <location filename="../EMailFolderTree.cpp" line="473"/>
        <source>Rename Folder</source>
        <translation>重命名文件夹</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="473"/>
        <source>New Folder</source>
        <translation>新建文件夹</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="481"/>
        <source>Rename this folder</source>
        <translation>重命名此文件夹</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="481"/>
        <source>Create a new folder</source>
        <translation>创建新文件夹</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="488"/>
        <source>Location: %1</source>
        <translation>位置：%1</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="495"/>
        <source>Folder name</source>
        <translation>文件夹名称</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="507"/>
        <source>Name:</source>
        <translation>名称：</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="512"/>
        <source>Rename</source>
        <translation>重命名</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="512"/>
        <source>Create</source>
        <translation>创建</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="552"/>
        <source>Enter a folder name.</source>
        <translation>请输入文件夹名称。</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="558"/>
        <source>Enter a name different from the current one.</source>
        <translation>请输入与当前名称不同的名称。</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="561"/>
        <source>A folder with this name is already there.</source>
        <translation>已存在同名文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="565"/>
        <source>Renamed on the mail server, with the folders in it.</source>
        <translation>已在邮件服务器上重命名，包括其中的文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="566"/>
        <source>The folder will be created on the mail server.</source>
        <translation>该文件夹将在邮件服务器上创建。</translation>
    </message>
</context>
<context>
    <name>EMailFolderTree</name>
    <message>
        <location filename="../EMailFolderTree.cpp" line="165"/>
        <source>Inbox</source>
        <translation>收件箱</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="182"/>
        <source>Saved Searches</source>
        <translation>已保存的搜索</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailFolderTree.cpp" line="222"/>
        <source>%n unread</source>
        <translation>
            <numerusform>%n 封未读</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="299"/>
        <location filename="../EMailFolderTree.cpp" line="315"/>
        <location filename="../EMailFolderTree.cpp" line="331"/>
        <source>New Folder...</source>
        <translation>新建文件夹...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="305"/>
        <source>Remove Saved Search</source>
        <translation>移除已保存的搜索</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="320"/>
        <source>Mark All as Read</source>
        <translation>全部标记为已读</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="325"/>
        <source>Search This Folder</source>
        <translation>搜索此文件夹</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="335"/>
        <source>Rename...</source>
        <translation>重命名...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="343"/>
        <source>Empty Trash...</source>
        <translation>清空回收站...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="346"/>
        <source>Delete Folder...</source>
        <translation>删除文件夹...</translation>
    </message>
    <message>
        <location filename="../EMailFolderTree.cpp" line="360"/>
        <source>It holds other folders. Delete or move those first.</source>
        <translation>其中包含其他文件夹。请先删除或移动这些文件夹。</translation>
    </message>
</context>
<context>
    <name>EMailHeaderView</name>
    <message>
        <location filename="../EMailHeaderView.cpp" line="77"/>
        <source>Filter headers</source>
        <translation>筛选邮件头</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="79"/>
        <source>Show only the headers whose name or value contains this text.</source>
        <translation>仅显示名称或值包含此文本的邮件头。</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="85"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="85"/>
        <source>Value</source>
        <translation>值</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="137"/>
        <source>Copy Value</source>
        <translation>复制值</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="138"/>
        <source>Copy Whole Field</source>
        <translation>复制整个字段</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="179"/>
        <source>No message is open.</source>
        <translation>没有打开的邮件。</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="206"/>
        <source>(malformed)</source>
        <translation>(格式错误)</translation>
    </message>
    <message>
        <location filename="../EMailHeaderView.cpp" line="256"/>
        <source>This message has no headers to show.</source>
        <translation>此邮件没有可显示的邮件头。</translation>
    </message>
</context>
<context>
    <name>EMailImapWorker</name>
    <message>
        <location filename="../EMailImapWorker.cpp" line="333"/>
        <source>The Inbox cannot be renamed or deleted.</source>
        <translation>收件箱无法重命名或删除。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="338"/>
        <source>The server keeps this folder for a purpose; it cannot be renamed or deleted here.</source>
        <translation>服务器保留此文件夹有其用途；无法在此重命名或删除。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="349"/>
        <source>A folder needs a name.</source>
        <translation>文件夹需要名称。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="354"/>
        <source>A folder name cannot contain &quot;%1&quot;.</source>
        <translation>文件夹名称不能包含“%1”。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="360"/>
        <source>A folder name cannot contain control characters.</source>
        <translation>文件夹名称不能包含控制字符。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="367"/>
        <source>A folder name cannot contain &quot;*&quot; or &quot;%&quot;.</source>
        <translation>文件夹名称不能包含“*”或“%”。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="810"/>
        <source>(This message&apos;s details could not be read)</source>
        <translation>（无法读取此邮件的详情）</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2160"/>
        <source>This account has no Drafts folder.</source>
        <translation>此账户没有草稿文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2241"/>
        <source>This server cannot move messages.</source>
        <translation>此服务器无法移动邮件。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2243"/>
        <source>The server offers neither MOVE nor UIDPLUS: moving a message would also remove the others marked for deletion.</source>
        <translation>服务器既不支持 MOVE 也不支持 UIDPLUS：移动邮件时也会一并删除其他标记为删除的邮件。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2335"/>
        <source>The server did not say which version of the folder these messages were listed from.</source>
        <translation>服务器未说明这些邮件是从哪个版本的文件夹中列出的。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2346"/>
        <source>This server cannot delete single messages.</source>
        <translation>此服务器无法删除单封邮件。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2347"/>
        <source>Without UIDPLUS, a message could only be deleted together with every other message marked for deletion.</source>
        <translation>若不支持 UIDPLUS，删除邮件时只能连同所有其他标记为删除的邮件一并删除。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2353"/>
        <source>Messages are deleted for good only from the Trash.</source>
        <translation>只有从回收站中删除的邮件才会被永久删除。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2458"/>
        <location filename="../EMailImapWorker.cpp" line="2464"/>
        <source>No folder was created.</source>
        <translation>未创建任何文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2465"/>
        <location filename="../EMailImapWorker.cpp" line="2519"/>
        <source>A folder with this name is already there.</source>
        <translation>已存在同名文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2496"/>
        <location filename="../EMailImapWorker.cpp" line="2501"/>
        <location filename="../EMailImapWorker.cpp" line="2507"/>
        <location filename="../EMailImapWorker.cpp" line="2518"/>
        <source>The folder was not renamed.</source>
        <translation>文件夹未重命名。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2502"/>
        <location filename="../EMailImapWorker.cpp" line="2552"/>
        <source>The server no longer lists this folder.</source>
        <translation>服务器不再列出此文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2551"/>
        <location filename="../EMailImapWorker.cpp" line="2557"/>
        <location filename="../EMailImapWorker.cpp" line="2563"/>
        <location filename="../EMailImapWorker.cpp" line="2579"/>
        <location filename="../EMailImapWorker.cpp" line="2587"/>
        <source>The folder was not deleted.</source>
        <translation>文件夹未删除。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2564"/>
        <source>It holds other folders. Delete or move those first.</source>
        <translation>其中包含其他文件夹。请先删除或移动这些文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="2580"/>
        <source>The server did not say whether the folder is empty.</source>
        <translation>服务器未说明此文件夹是否为空。</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailImapWorker.cpp" line="2588"/>
        <source>It still holds %Ln message(s). Move them to the Trash first.</source>
        <translation>
            <numerusform>其中仍有 %Ln 封邮件。请先将它们移到废纸篓。</numerusform>
        </translation>
    </message>
    <message>
        <source>It offers neither MOVE nor UIDPLUS, so a message could only be moved by removing others with it. Nothing was moved.</source>
        <translation type="vanished">它既不支持 MOVE 也不支持 UIDPLUS，因此移动邮件时只能将其与其他邮件一并删除。未移动任何邮件。</translation>
    </message>
</context>
<context>
    <name>EMailMailboxSession</name>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="131"/>
        <source>Created the folder %1.</source>
        <translation>已创建文件夹 %1。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="160"/>
        <source>Renamed %1 to %2.</source>
        <translation>已将 %1 重命名为 %2。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="172"/>
        <source>Deleted the folder %1.</source>
        <translation>已删除文件夹 %1。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="203"/>
        <source>Connecting...</source>
        <translation>正在连接...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="224"/>
        <source>Connecting again...</source>
        <translation>正在重新连接...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="521"/>
        <location filename="../EMailMailboxSession.cpp" line="1143"/>
        <source>Checking for new messages...</source>
        <translation>正在检查新邮件...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="583"/>
        <source>Searching...</source>
        <translation>正在搜索...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="605"/>
        <source>Searching %1 (%2 of %3)...</source>
        <translation>正在搜索 %1（%2/%3）...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="711"/>
        <source>Loading messages...</source>
        <translation>正在加载邮件...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="977"/>
        <location filename="../EMailMailboxSession.cpp" line="1091"/>
        <source>Loading folders...</source>
        <translation>正在加载文件夹...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxSession.cpp" line="1551"/>
        <source>Inbox</source>
        <translation>收件箱</translation>
    </message>
</context>
<context>
    <name>EMailMailboxTask</name>
    <message>
        <location filename="../EMailMailboxTask.cpp" line="115"/>
        <source>The account&apos;s mailbox cannot be opened.</source>
        <translation>无法打开该账户的邮箱。</translation>
    </message>
</context>
<context>
    <name>EMailMailboxView</name>
    <message>
        <location filename="../EMailMailboxView.cpp" line="433"/>
        <location filename="../EMailMailboxView.cpp" line="2551"/>
        <source>Stopped.</source>
        <translation>已停止。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="441"/>
        <source>The server did not take the change: %1</source>
        <translation>服务器未接受更改：%1</translation>
    </message>
    <message numerus="yes">
        <source>Moved %n message(s) to %1.</source>
        <translation type="vanished">
            <numerusform>已将 %n 封邮件移动到 %1。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="453"/>
        <source>Nothing was moved: %1</source>
        <translation>未移动任何邮件：%1</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="596"/>
        <source>Drag one message at a time.</source>
        <translation>一次只能拖动一封邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="597"/>
        <source>Wait until the message has been downloaded, then drag it.</source>
        <translation>请等待邮件下载完成后再拖动。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="705"/>
        <source>Messages listed, and how many of them are selected or verified; the unread count is the folder&apos;s. Messages hidden by the filter are not counted.</source>
        <translation>已列出的邮件，以及其中已选中或已验证的数量；未读数属于该文件夹。被筛选器隐藏的邮件不计入。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="728"/>
        <source>Newer messages</source>
        <translation>较新的邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="733"/>
        <source>Older messages</source>
        <translation>较旧的邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="797"/>
        <source>Try Again</source>
        <translation>重试</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="812"/>
        <source>Details</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="817"/>
        <location filename="../EMailMailboxView.cpp" line="1456"/>
        <source>Settings...</source>
        <translation>设置...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="843"/>
        <source>Show the Folder List</source>
        <translation>显示文件夹列表</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="847"/>
        <source>The Mailbox is too narrow for it.</source>
        <translation>邮箱窗口太窄，无法显示。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="543"/>
        <source>The account whose mail is shown</source>
        <translation>显示邮件的账户</translation>
    </message>
    <message>
        <source>Words match the subject or the sender. Narrow it down with from:, to:, subject:, body:, before: and after: (YYYY-MM-DD), is:unread, is:flagged, is:signed, is:encrypted, has:attachment and larger: (such as 2M). Typing filters the messages already listed; Enter asks the server, which also searches body:.</source>
        <translation type="vanished">搜索词会匹配主题或发件人。可用 from:、to:、subject:、body:、before: 和 after:（YYYY-MM-DD）、is:unread、is:flagged、is:signed、is:encrypted、has:attachment 以及 larger:（例如 2M）缩小范围。输入时会筛选已列出的邮件；按 Enter 则向服务器查询，服务器还会搜索 body:。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2486"/>
        <source>This Folder</source>
        <translation>此文件夹</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2483"/>
        <source>Search In</source>
        <translation>搜索范围</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1217"/>
        <location filename="../EMailMailboxView.cpp" line="2486"/>
        <source>All Folders</source>
        <translation>所有文件夹</translation>
    </message>
    <message>
        <source>Where Enter searches: the folder shown, or every folder of the account</source>
        <translation type="vanished">按 Enter 时的搜索范围：当前显示的文件夹，或该账户的所有文件夹</translation>
    </message>
    <message>
        <source>Search subject or sender</source>
        <translation type="vanished">搜索主题或发件人</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="908"/>
        <source>Write</source>
        <translation>撰写</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="909"/>
        <source>Write a new message in a tab of its own</source>
        <translation>在单独的标签页中撰写新邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="926"/>
        <source>View</source>
        <translation>视图</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2494"/>
        <source>Save This Search...</source>
        <translation>保存此搜索...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2495"/>
        <source>Keep the search typed above among the folders.</source>
        <translation>将上方输入的搜索保留在文件夹列表中。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="933"/>
        <source>More</source>
        <translation>更多</translation>
    </message>
    <message>
        <source>Check for new messages</source>
        <translation type="vanished">检查新邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="867"/>
        <source>Words match the subject or the sender. Narrow it down with from:, to:, subject:, body:, before: and after: (YYYY-MM-DD), is:read, is:unread, is:flagged, is:unflagged, is:signed, is:encrypted, has:attachment and larger: (such as 2M). Typing filters the messages already listed; Enter asks the server, which also searches body:. Escape clears it.</source>
        <translation>搜索词会匹配主题或发件人。可用 from:、to:、subject:、body:、before: 和 after:（YYYY-MM-DD）、is:read、is:unread、is:flagged、is:unflagged、is:signed、is:encrypted、has:attachment 以及 larger:（例如 2M）缩小范围。输入时会筛选已列出的邮件；按 Enter 则向服务器查询，服务器还会搜索 body:。按 Escape 清除。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="883"/>
        <source>Show Only...</source>
        <translation>仅显示...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="961"/>
        <source>Add a mail account to read your mail here.</source>
        <translation>添加邮件账户以在此阅读邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="973"/>
        <location filename="../EMailMailboxView.cpp" line="1454"/>
        <source>Add Account...</source>
        <translation>添加账户...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1011"/>
        <location filename="../EMailMailboxView.cpp" line="2731"/>
        <source>Select a message to see what it is.</source>
        <translation>选择一封邮件以查看其内容。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1207"/>
        <source>Hide the folder list</source>
        <translation>隐藏文件夹列表</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1227"/>
        <source>Choose a folder</source>
        <translation>选择文件夹</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1245"/>
        <source>Messages</source>
        <translation>邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1246"/>
        <location filename="../EMailMailboxView.cpp" line="1253"/>
        <source>Fit the Width</source>
        <translation>适应宽度</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1246"/>
        <source>Two Lines Each</source>
        <translation>每项两行</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1246"/>
        <source>Table</source>
        <translation>表格</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1252"/>
        <source>Message Card</source>
        <translation>邮件卡片</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1253"/>
        <source>Beside the List</source>
        <translation>列表旁边</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1253"/>
        <source>Below the List</source>
        <translation>列表下方</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1261"/>
        <source>Folder List</source>
        <translation>文件夹列表</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1266"/>
        <source>Group Replies into Threads</source>
        <translation>将回复按会话分组</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1270"/>
        <source>Reuse One Tab for Reading</source>
        <translation>阅读时复用一个标签页</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1277"/>
        <source>Columns</source>
        <translation>列</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1279"/>
        <source>Sort By</source>
        <translation>排序方式</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1300"/>
        <location filename="../EMailMailboxView.cpp" line="2061"/>
        <source>Date</source>
        <translation>日期</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1302"/>
        <location filename="../EMailMailboxView.cpp" line="2060"/>
        <source>Recipients</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1302"/>
        <location filename="../EMailMailboxView.cpp" line="2060"/>
        <source>Sender</source>
        <translation>发件人</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1303"/>
        <source>Subject</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1304"/>
        <location filename="../EMailMailboxView.cpp" line="2062"/>
        <source>Size</source>
        <translation>大小</translation>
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
        <translation>反向排序</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1352"/>
        <source>Stop</source>
        <translation>停止</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1356"/>
        <source>Check for New Mail (%1)</source>
        <translation>检查新邮件（%1）</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1403"/>
        <source>no server is configured</source>
        <translation>未配置服务器</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1405"/>
        <source>no username is configured</source>
        <translation>未配置用户名</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1407"/>
        <location filename="../EMailMailboxView.cpp" line="1511"/>
        <source>no password is stored</source>
        <translation>未存储密码</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1458"/>
        <source>Clear Cached Mail</source>
        <translation>清除缓存的邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1460"/>
        <source>Forget the folders, messages and signature checks kept for this account. They are read from the server again.</source>
        <translation>忘记为此账户保留的文件夹、邮件和签名检查结果。它们将再次从服务器读取。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1468"/>
        <source>The cached mail of this account was cleared.</source>
        <translation>此账户的缓存邮件已清除。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1496"/>
        <source>No account can be opened. Check Settings, under Mail Accounts.</source>
        <translation>无法打开任何账户。请检查“设置”中的“邮件账户”。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1503"/>
        <source>This account cannot be opened: %1.</source>
        <translation>无法打开此账户：%1。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1515"/>
        <source>No password is stored for this account. Set one in Settings, under Mail Accounts, then use Refresh.</source>
        <translation>此账户未存储密码。请在“设置”中的“邮件账户”下设置密码，然后使用刷新。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="853"/>
        <location filename="../EMailMailboxView.cpp" line="1534"/>
        <source>Mail Accounts</source>
        <translation>邮件账户</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="447"/>
        <source>Moved %Ln message(s) to %1.</source>
        <translation>
            <numerusform>已将 %Ln 封邮件移动到 %1。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="461"/>
        <source>Nothing was deleted: %1 changed on the server since it was listed.</source>
        <translation>未删除任何内容：%1 自列出后已在服务器上发生更改。</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="467"/>
        <source>Deleted %Ln message(s) for good.</source>
        <translation>
            <numerusform>已永久删除 %Ln 封邮件。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="474"/>
        <source>Nothing was deleted: %1</source>
        <translation>未删除任何内容：%1</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="492"/>
        <source>The connection was lost before the server answered. The folder list shows what the server holds once connected again.</source>
        <translation>服务器应答前连接已断开。重新连接后，文件夹列表将显示服务器上的内容。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1535"/>
        <source>The stored mail accounts could not be read by this version, so it will not change them. Use Settings, under Mail Accounts.</source>
        <translation>此版本无法读取已存储的邮件账户，因此不会更改它们。请使用“设置”中的“邮件账户”。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1573"/>
        <source>%1, in all folders</source>
        <translation>%1，在所有文件夹中</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1574"/>
        <source>%1, in %2</source>
        <translation>%1，在 %2 中</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1620"/>
        <source>Every message in %1 is marked read.</source>
        <translation>%1 中的每封邮件都已标记为已读。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1638"/>
        <source>Save Search</source>
        <translation>保存搜索</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1640"/>
        <source>Name it. It is kept for this account, and searches all of its folders.</source>
        <translation>为其命名。它将保留在此账户中，并搜索该账户的所有文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1642"/>
        <source>Name it. It is kept for this account, and runs in the folder it was saved in.</source>
        <translation>为其命名。它将保留在此账户中，并在保存时所在的文件夹中运行。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1780"/>
        <source>Showing the newest %1 matches in all folders.</source>
        <translation>显示所有文件夹中最新的 %1 个匹配项。</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1781"/>
        <source>%n match(es) in all folders.</source>
        <translation>
            <numerusform>所有文件夹中共有 %n 个匹配项。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1785"/>
        <source>%n match(es) on the server.</source>
        <translation>
            <numerusform>服务器上有 %n 个匹配项。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1784"/>
        <source>Showing the first %1 matches.</source>
        <translation>显示前 %1 个匹配项。</translation>
    </message>
    <message>
        <source>Unknown sender</source>
        <translation type="vanished">未知发件人</translation>
    </message>
    <message>
        <source>(no subject)</source>
        <translation type="obsolete">（无主题）</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1856"/>
        <source>%1-%2 of %3</source>
        <translation>%1-%2 / %3</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1872"/>
        <source>Nothing left to read on this page.</source>
        <translation>此页已没有可阅读的邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1874"/>
        <source>Nothing to decrypt on this page.</source>
        <translation>此页没有可解密的邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1877"/>
        <source>No message listed matches. Press Enter to ask the server.</source>
        <translation>已列出的邮件中没有匹配项。按 Enter 向服务器查询。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1884"/>
        <source>Loading...</source>
        <translation>正在加载...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1889"/>
        <source>No message in any folder matches that search.</source>
        <translation>任何文件夹中都没有符合该搜索条件的邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1891"/>
        <source>No message in this folder matches that search.</source>
        <translation>此文件夹中没有符合该搜索条件的邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1893"/>
        <source>This folder is empty.</source>
        <translation>此文件夹为空。</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1908"/>
        <source>%n message(s)</source>
        <translation>
            <numerusform>%n 封邮件</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="1909"/>
        <source>%1 of %n message(s)</source>
        <translation>
            <numerusform>%1 / %n 封邮件</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1912"/>
        <source>%1 selected</source>
        <translation>已选择 %1 封</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1914"/>
        <source>%1 new</source>
        <translation>%1 封新邮件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1920"/>
        <source>%1 to decrypt</source>
        <translation>%1 封待解密</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1932"/>
        <source>%1 unread</source>
        <translation>%1 封未读</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1935"/>
        <source>%1 verified</source>
        <translation>%1 封已验证</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2058"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2064"/>
        <source>Attachments</source>
        <translation>附件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2120"/>
        <source>The account this message is in is no longer set up.</source>
        <translation>此邮件所属的账户已不再配置。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2166"/>
        <source>The folder this message was in is no longer there.</source>
        <translation>此邮件所在的文件夹已不存在。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2177"/>
        <source>The folder was re-created on the server, so this message cannot be found by its place.</source>
        <translation>该文件夹已在服务器上重新创建，因此无法按位置找到此邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2179"/>
        <source>The message is not on this page of the folder.</source>
        <translation>此邮件不在该文件夹的当前页面上。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2240"/>
        <source>Wait for the last move to finish.</source>
        <translation>请等待上一次移动完成。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2268"/>
        <source>This cannot be undone.</source>
        <translation>此操作无法撤销。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2281"/>
        <source>Delete Permanently</source>
        <translation>永久删除</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2282"/>
        <source>Delete %Ln message(s) in %1 for good?</source>
        <translation>
            <numerusform>要永久删除 %1 中的 %Ln 封邮件吗？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2284"/>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2293"/>
        <location filename="../EMailMailboxView.cpp" line="2338"/>
        <source>Nothing was deleted: wait for the last change to finish, and try again.</source>
        <translation>未删除任何内容：请等待上一次更改完成，然后重试。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2312"/>
        <source>The Trash cannot be emptied now. Wait for the last change to finish, and try again.</source>
        <translation>现在无法清空回收站。请等待上一次更改完成，然后重试。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2316"/>
        <source>Counting the messages in the Trash...</source>
        <translation>正在统计回收站中的邮件...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2322"/>
        <source>The Trash is empty.</source>
        <translation>回收站为空。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2328"/>
        <location filename="../EMailMailboxView.cpp" line="2331"/>
        <source>Empty Trash</source>
        <translation>清空回收站</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2329"/>
        <source>Delete the %Ln message(s) in %1 for good?</source>
        <translation>
            <numerusform>要永久删除 %1 中的 %Ln 封邮件吗？</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2345"/>
        <source>The folders cannot be changed now. Wait for the last change to finish, and try again.</source>
        <translation>现在无法更改文件夹。请等待上一次更改完成，然后重试。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2402"/>
        <location filename="../EMailMailboxView.cpp" line="2407"/>
        <source>Delete Folder</source>
        <translation>删除文件夹</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2403"/>
        <source>Delete the folder %1?

Only an empty folder is deleted: the server is asked first, and a folder that still holds messages or other folders is kept.</source>
        <translation>要删除文件夹 %1 吗？

只会删除空文件夹：会先询问服务器，仍包含邮件或其他文件夹的文件夹将保留。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2458"/>
        <source>Filter what is listed, or press Enter to search all folders</source>
        <translation>筛选已列出的内容，或按 Enter 搜索所有文件夹</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2459"/>
        <source>Filter this page, or press Enter to search the folder</source>
        <translation>筛选此页面，或按 Enter 搜索该文件夹</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2474"/>
        <source>Unread</source>
        <translation>未读</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2475"/>
        <source>Flagged</source>
        <translation>已标记</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2477"/>
        <source>Encrypted to Me</source>
        <translation>已加密给我</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2478"/>
        <source>Signed</source>
        <translation>已签名</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2479"/>
        <source>Signer&apos;s Key Missing</source>
        <translation>缺少签署人密钥</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2480"/>
        <source>Has Attachments</source>
        <translation>有附件</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2530"/>
        <source>the password was refused</source>
        <translation>密码被拒绝</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2533"/>
        <source>the server was not found</source>
        <translation>未找到服务器</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2539"/>
        <source>the secure connection was refused</source>
        <translation>安全连接被拒绝</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2559"/>
        <source>The connection was lost. Connecting again...</source>
        <translation>连接已断开。正在重新连接...</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2630"/>
        <source>%n message(s) selected.</source>
        <translation>
            <numerusform>已选择 %n 封邮件。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2661"/>
        <location filename="../EMailMailboxView.cpp" line="3208"/>
        <location filename="../EMailMailboxView.cpp" line="3270"/>
        <source>This message is too large for this application to open.</source>
        <translation>该邮件太大，此应用程序无法打开。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2674"/>
        <source>That message came back empty.</source>
        <translation>该邮件内容为空。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2915"/>
        <source>None of the selected messages is signed.</source>
        <translation>所选邮件均未签名。</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2930"/>
        <source>Verifying %n message(s)...</source>
        <translation>
            <numerusform>正在验证 %n 封邮件...</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2958"/>
        <source>%n with a good signature</source>
        <translation>
            <numerusform>%n 封签名有效</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2959"/>
        <source>%n with a bad signature</source>
        <translation>
            <numerusform>%n 封签名无效</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2961"/>
        <source>%n whose signer&apos;s key is missing</source>
        <translation>
            <numerusform>%n 封缺少签署人密钥</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2963"/>
        <source>%n with a caveat or not checked</source>
        <translation>
            <numerusform>%n 封存在警告或未检查</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMailboxView.cpp" line="2965"/>
        <source>Verified %n signed message(s): %1.</source>
        <translation>
            <numerusform>已验证 %n 封签名邮件：%1。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2989"/>
        <source>Open in Tab</source>
        <translation>在标签页中打开</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2995"/>
        <location filename="../EMailMailboxView.cpp" line="3069"/>
        <source>Mark as Read</source>
        <translation>标记为已读</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3005"/>
        <source>Next Unread</source>
        <translation>下一封未读</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3012"/>
        <source>Move to Trash</source>
        <translation>移到回收站</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3016"/>
        <source>Archive</source>
        <translation>归档</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3022"/>
        <source>Delete Permanently...</source>
        <translation>永久删除...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3040"/>
        <source>Reply</source>
        <translation>回复</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3042"/>
        <source>Reply All</source>
        <translation>全部回复</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3046"/>
        <source>Forward</source>
        <translation>转发</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3049"/>
        <source>Send...</source>
        <translation>发送...</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3070"/>
        <source>Mark as Unread</source>
        <translation>标记为未读</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3073"/>
        <source>Unflag</source>
        <translation>取消标记</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3126"/>
        <source>Move To</source>
        <translation>移动到</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3194"/>
        <source>No other unread message on this page.</source>
        <translation>此页没有其他未读邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3195"/>
        <source>No other unread message.</source>
        <translation>没有其他未读邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3297"/>
        <source>This message could not be read.</source>
        <translation>无法读取此邮件。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3316"/>
        <source>Decrypt it first (%1), then forward it.</source>
        <translation>请先解密（%1），然后再转发。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3331"/>
        <source>Nothing is quoted: the message is still encrypted.</source>
        <translation>未引用任何内容：此邮件仍处于加密状态。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3363"/>
        <source>This draft needs a sender and at least one recipient before it can be sent. Open it in a tab to finish it.</source>
        <translation>此草稿需要发件人和至少一个接收者才能发送。请在标签页中打开以完成编辑。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3367"/>
        <source>This draft could not be read.</source>
        <translation>无法读取此草稿。</translation>
    </message>
    <message>
        <source>Remove Flag</source>
        <translation type="vanished">移除标记</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3000"/>
        <location filename="../EMailMailboxView.cpp" line="3072"/>
        <source>Flag</source>
        <translation>标记</translation>
    </message>
    <message>
        <source>Open</source>
        <translation type="vanished">打开</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3129"/>
        <source>Copy Subject</source>
        <translation>复制主题</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3131"/>
        <source>Copy Sender</source>
        <translation>复制发件人</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="3133"/>
        <source>Copy Message-ID</source>
        <translation>复制 Message-ID</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1509"/>
        <source>Password Not Saved</source>
        <translation>密码未保存</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="1510"/>
        <source>The password for %1 could not be stored, so the account cannot sign in. Enter it again in Settings, under Mail Accounts.</source>
        <translation>无法保存 %1 的密码，因此该账户无法登录。请在“设置”的“邮件账户”中重新输入。</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="460"/>
        <source>Copied, but not removed from this folder: %1</source>
        <translation>已复制，但未从此文件夹中移除：%1</translation>
    </message>
    <message>
        <location filename="../EMailMailboxView.cpp" line="2333"/>
        <source>the server does not take a password</source>
        <translation>服务器不接受密码</translation>
    </message>
</context>
<context>
    <name>EMailMessageCard</name>
    <message numerus="yes">
        <location filename="../EMailMessageCard.cpp" line="191"/>
        <source>%1 and %n more</source>
        <translation>
            <numerusform>%1 及另外 %n 个</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="244"/>
        <source>From</source>
        <translation>发件人</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="245"/>
        <source>To</source>
        <translation>收件人</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="246"/>
        <source>Cc</source>
        <translation>抄送</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="247"/>
        <source>Date</source>
        <translation>日期</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="248"/>
        <source>In</source>
        <translation>位于</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="272"/>
        <location filename="../EMailMessageCard.cpp" line="636"/>
        <source>Import the Signer&apos;s Key</source>
        <translation>导入签署人的密钥</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="275"/>
        <location filename="../EMailMessageCard.cpp" line="638"/>
        <source>Imports the key that signed this message from the copy the message carries. Only that key is imported, and nothing is looked up online.</source>
        <translation>从消息自带的副本中导入签署此消息的密钥。仅导入该密钥，不会在线查找任何内容。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="334"/>
        <location filename="../EMailMessageCard.cpp" line="809"/>
        <source>Verify and Decrypt are in the Operations menu.</source>
        <translation>验证和解密位于“操作”菜单中。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="391"/>
        <source>(no subject)</source>
        <translation>（无主题）</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="392"/>
        <source>Unknown sender</source>
        <translation>未知发件人</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="401"/>
        <source>No date</source>
        <translation>无日期</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailMessageCard.cpp" line="411"/>
        <source>%n attachment(s)</source>
        <translation>
            <numerusform>%n 个附件</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="616"/>
        <source>%1, checking...</source>
        <translation>%1，正在检查...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="631"/>
        <source>Import the Sender&apos;s Key</source>
        <translation>导入发件人的密钥</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="633"/>
        <source>Imports the key the sender&apos;s Autocrypt header carries. Nothing is looked up online.</source>
        <translation>导入发件人 Autocrypt 头中携带的密钥。不会在线查询任何内容。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="645"/>
        <source>The message carries its sender&apos;s key, unverified: nothing in it shows the key is really theirs.</source>
        <translation>邮件携带了发件人的密钥，但未经验证：其中没有任何内容能证明该密钥确实属于发件人。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="676"/>
        <source>Key Details</source>
        <translation>密钥详情</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="697"/>
        <location filename="../EMailMessageCard.cpp" line="720"/>
        <source>Unknown key</source>
        <translation>未知密钥</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="702"/>
        <location filename="../EMailMessageCard.cpp" line="724"/>
        <source>your key</source>
        <translation>你的密钥</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="705"/>
        <source>not in your keyring, and not in the message</source>
        <translation>不在你的密钥环中，也不在邮件中</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="706"/>
        <location filename="../EMailMessageCard.cpp" line="726"/>
        <source>not in your keyring</source>
        <translation>不在你的密钥环中</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="708"/>
        <source>Signed by %1</source>
        <translation>签署者：%1</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="718"/>
        <source>A hidden recipient</source>
        <translation>隐藏的接收者</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="728"/>
        <source>Encrypted to %1</source>
        <translation>已加密至 %1</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="737"/>
        <source>You can decrypt it here.</source>
        <translation>你可以在此处解密。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="740"/>
        <source>None of these keys is yours, so it cannot be decrypted here.</source>
        <translation>这些密钥中没有你的密钥，因此无法在此处解密。</translation>
    </message>
    <message>
        <source>It is open in a tab. &lt;a href=&quot;open&quot;&gt;Show it&lt;/a&gt;</source>
        <translation type="vanished">已在标签页中打开。&lt;a href=&quot;open&quot;&gt;显示&lt;/a&gt;</translation>
    </message>
    <message>
        <source>Open in a tab</source>
        <translation type="vanished">在标签页中打开</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="789"/>
        <source>Downloading the message...</source>
        <translation>正在下载邮件...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="791"/>
        <source>Reading the message...</source>
        <translation>正在读取邮件...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="852"/>
        <source>Importing the key. The signature is checked again once it is in your keyring.</source>
        <translation>正在导入密钥。密钥加入密钥环后将重新检查签名。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="829"/>
        <location filename="../EMailMessageCard.cpp" line="859"/>
        <source>The key could not be imported.</source>
        <translation>无法导入该密钥。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="754"/>
        <source>It is open in a tab. &lt;a href=&quot;open&quot;&gt;Show Tab&lt;/a&gt;</source>
        <translation>已在标签页中打开。&lt;a href=&quot;open&quot;&gt;显示标签页&lt;/a&gt;</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="756"/>
        <source>Open in Tab</source>
        <translation>在标签页中打开</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="769"/>
        <source>Send...</source>
        <translation>发送...</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="771"/>
        <source>Reply</source>
        <translation>回复</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="772"/>
        <source>Reply All</source>
        <translation>全部回复</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="773"/>
        <source>Forward</source>
        <translation>转发</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="804"/>
        <source>Press %1 to decrypt it (Operations menu).</source>
        <translation>按 %1 进行解密（“操作”菜单）。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="825"/>
        <source>Importing the sender&apos;s key. It is unverified: compare its fingerprint with them before you rely on it.</source>
        <translation>正在导入发件人的密钥。该密钥未经验证：在依赖它之前，请与发件人核对指纹。</translation>
    </message>
    <message>
        <location filename="../EMailMessageCard.cpp" line="865"/>
        <source>The key this message carries is not the one that signed it, so nothing was imported.</source>
        <translation>此邮件携带的密钥并非签署该邮件的密钥，因此未导入任何内容。</translation>
    </message>
</context>
<context>
    <name>EMailMessageModel</name>
    <message>
        <location filename="../EMailMessageModel.cpp" line="379"/>
        <source>To</source>
        <translation>收件人</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="379"/>
        <source>From</source>
        <translation>发件人</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="381"/>
        <source>Subject</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="383"/>
        <source>Date</source>
        <translation>日期</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="385"/>
        <source>Size</source>
        <translation>大小</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="387"/>
        <source>OpenPGP</source>
        <translation>OpenPGP</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="389"/>
        <source>Folder</source>
        <translation>文件夹</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="397"/>
        <source>Unread, flagged, answered or open in a tab</source>
        <translation>未读、已标记、已回复或在标签页中打开</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="399"/>
        <source>Attachments</source>
        <translation>附件</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="401"/>
        <source>Whether the message is signed or encrypted, and what checking it found</source>
        <translation>邮件是否已签名或加密，以及检查结果</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="462"/>
        <source>(no recipient)</source>
        <translation>（无接收者）</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="464"/>
        <source>Unknown sender</source>
        <translation>未知发件人</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="468"/>
        <source>(no subject)</source>
        <translation>（无主题）</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="501"/>
        <source>Encrypted to you</source>
        <translation>已加密给你</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="503"/>
        <source>Encrypted, no key</source>
        <translation>已加密，无密钥</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="505"/>
        <source>Encrypted</source>
        <translation>已加密</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="512"/>
        <source>Checking...</source>
        <translation>正在检查...</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="514"/>
        <source>Signer key missing</source>
        <translation>缺少签署人密钥</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="516"/>
        <source>Verified</source>
        <translation>已验证</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="518"/>
        <source>Bad signature</source>
        <translation>签名无效</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="521"/>
        <source>Signed, with a caveat</source>
        <translation>已签名，但有警告</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="524"/>
        <source>Not checked</source>
        <translation>未检查</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="526"/>
        <source>Signed</source>
        <translation>已签名</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="564"/>
        <source>Unread</source>
        <translation>未读</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="565"/>
        <source>Flagged</source>
        <translation>已标记</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="566"/>
        <source>Answered</source>
        <translation>已回复</translation>
    </message>
    <message>
        <location filename="../EMailMessageModel.cpp" line="567"/>
        <source>Open in a tab</source>
        <translation>在标签页中打开</translation>
    </message>
</context>
<context>
    <name>EMailMetaDataDialog</name>
    <message>
        <source>Message</source>
        <translation type="vanished">邮件消息</translation>
    </message>
    <message>
        <source>From</source>
        <translation type="vanished">发件人</translation>
    </message>
    <message>
        <source>To</source>
        <translation type="vanished">收件人</translation>
    </message>
    <message>
        <source>CC</source>
        <translation type="vanished">抄送</translation>
    </message>
    <message>
        <source>BCC</source>
        <translation type="vanished">密送</translation>
    </message>
    <message>
        <source>Subject</source>
        <translation type="vanished">主题</translation>
    </message>
    <message>
        <source>Tips: You can fill in multiple email addresses, please separate them with &quot;;&quot;, except for the &apos;From&apos; field.</source>
        <translation type="vanished">提示： 您可以填写多个电子邮件地址，请用&quot;;&quot;分隔，但&apos;发件人&apos;字段除外。</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation type="vanished">取消</translation>
    </message>
    <message>
        <source>OK</source>
        <translation type="vanished">确认</translation>
    </message>
    <message>
        <source>The &apos;From&apos; field cannot be empty.</source>
        <translation type="vanished">&apos;发件人&apos;字段不能为空。</translation>
    </message>
    <message>
        <source>The &apos;From&apos; field must contain a valid email address.</source>
        <translation type="vanished">&apos;发件人&apos;字段必须包含有效的电子邮件地址。</translation>
    </message>
    <message>
        <source>The &apos;To&apos; field cannot be empty.</source>
        <translation type="vanished">收件人&apos;字段不能为空。</translation>
    </message>
    <message>
        <source>One or more &apos;To&apos; addresses are invalid. Please separate multiple addresses with &quot;;&quot;.</source>
        <translation type="vanished">一个或多个&apos;收件人&apos;地址无效。请用&quot;;&quot;分隔多个地址。</translation>
    </message>
    <message>
        <source>One or more &apos;CC&apos; addresses are invalid. Please separate multiple addresses with &quot;;&quot;.</source>
        <translation type="vanished">一个或多个 &apos;抄送&apos; 地址无效。请用&quot;;&quot;分隔多个地址。</translation>
    </message>
    <message>
        <source>One or more &apos;BCC&apos; addresses are invalid. Please separate multiple addresses with &quot;;&quot;.</source>
        <translation type="vanished">一个或多个 &apos;密送&apos; 地址无效。请用&quot;;&quot;分隔多个地址。</translation>
    </message>
    <message>
        <source>The &apos;Subject&apos; field cannot be empty.</source>
        <translation type="vanished">主题&apos;字段不能为空。</translation>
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
        <translation type="vanished"># EML 数据错误

提供的 EML 数据不符合 RFC 3156 标准，无法处理。

**详细信息：** %1

### 什么是 EML 数据？
EML 是一种用于表示电子邮件的文件格式，通常包含头部、正文、附件和元数据。验证需要完整且结构正确的 EML 数据。

### 建议解决方案
1. 验证 EML 数据是否完整，并符合 RFC 3156 规定的结构。
2. 查阅 EML 结构的官方文档： %2

修正 EML 数据后，请重试该操作。</translation>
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
        <translation type="vanished"># 电子邮件操作错误

电子邮件操作过程中发生错误，无法完成处理。

**详细信息：**
- **错误代码：** %1
- **错误信息：** %2

### 可能原因
1. 电子邮件数据可能不完整或已损坏。
2. 所选 GPG 密钥缺乏必要的权限。
3. GPG 环境或配置存在问题。

### 建议解决方案
1. 确保电子邮件数据完整且符合预期格式。
2. 验证 GPG 密钥是否具有所需的访问权限。
3. 检查您的 GPG 环境和配置设置。
4. 查看上述错误详细信息或应用程序日志以进行进一步排查。

如果问题仍然存在，请寻求技术支持或查阅相关文档。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="106"/>
        <location filename="../EMailModule.cpp" line="222"/>
        <source>From</source>
        <translation>发件人</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="105"/>
        <source>E-Mail</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="107"/>
        <location filename="../EMailModule.cpp" line="225"/>
        <source>To</source>
        <translation>收件人</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="108"/>
        <location filename="../EMailModule.cpp" line="228"/>
        <source>Subject</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="109"/>
        <location filename="../EMailModule.cpp" line="231"/>
        <source>CC</source>
        <translation>抄送</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="110"/>
        <location filename="../EMailModule.cpp" line="234"/>
        <source>BCC</source>
        <translation>密送</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="111"/>
        <location filename="../EMailModule.cpp" line="237"/>
        <source>Date</source>
        <translation>日期</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="118"/>
        <source>OpenPGP</source>
        <translation>OpenPGP</translation>
    </message>
    <message>
        <source>Signed EML Data Hash (SHA1)</source>
        <translation type="vanished">已签名 EML 数据哈希值 (SHA1)</translation>
    </message>
    <message>
        <source>Message Integrity Check Algorithm</source>
        <translation type="vanished">消息完整性检查算法</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="122"/>
        <location filename="../EMailModule.cpp" line="819"/>
        <location filename="../EMailModule.cpp" line="1558"/>
        <source>Digest of Signed MIME Entity (SHA-256)</source>
        <translation>已签名 MIME 实体的摘要 (SHA-256)</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="125"/>
        <location filename="../EMailModule.cpp" line="823"/>
        <location filename="../EMailModule.cpp" line="1563"/>
        <source>Declared Signature Hash (micalg)</source>
        <translation>声明的签名哈希值 (micalg)</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1780"/>
        <source>Attachments</source>
        <translation>附件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="180"/>
        <source>Encryption Recipient</source>
        <translation>加密接收者</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="181"/>
        <source>Recipient</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="182"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <source>encrypted to</source>
        <translation type="vanished">加密至</translation>
    </message>
    <message>
        <source>encrypted to, not in the headers</source>
        <translation type="vanished">加密至，未包含在邮件头中</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1825"/>
        <source>Hidden recipient</source>
        <translation>隐藏接收者</translation>
    </message>
    <message>
        <source>the sender withheld this key id</source>
        <translation type="vanished">发件人未提供此密钥 ID</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1835"/>
        <source>Recipient Check</source>
        <translation>接收者检查</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="290"/>
        <source>DETAILS</source>
        <translation>详情</translation>
    </message>
    <message>
        <source>Decrypt</source>
        <translation type="vanished">解密</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="292"/>
        <source>RECIPIENT</source>
        <translation>接收者</translation>
    </message>
    <message>
        <source>Sign</source>
        <translation type="vanished">签名</translation>
    </message>
    <message>
        <source>Verify</source>
        <translation type="vanished">验证</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="294"/>
        <source>SIGNER</source>
        <translation>签署人</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="454"/>
        <source>Check before sending</source>
        <translation>发送前检查</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="455"/>
        <source>Check before exporting</source>
        <translation>导出前检查</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="458"/>
        <source>Something about this message is worth checking before you send it.</source>
        <translation>此消息中有某些内容值得在发送前检查。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="461"/>
        <source>Something about this message is worth checking before you save it.</source>
        <translation>此消息中有某些内容值得在保存前检查。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="471"/>
        <source>Continue to Send</source>
        <translation>继续发送</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="500"/>
        <source>This message is not laid out the way an OpenPGP e-mail must be (RFC 3156), so it cannot be processed. %1</source>
        <translation>此消息的布局不符合 OpenPGP 电子邮件的要求（RFC 3156），因此无法处理。%1</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="507"/>
        <source>The e-mail operation could not be completed. %1 (code %2)</source>
        <translation>电子邮件操作无法完成。%1（代码 %2）</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="683"/>
        <source> The bytes the signature covers were rewritten after it was made: their line endings are no longer CRLF. This is usually caused by a program that changed them while saving or copying the message. Checking the signature requires the original bytes.</source>
        <translation> 签名所覆盖的字节在签名生成后被重写：其行尾不再是 CRLF。这通常是由某个程序在保存或复制消息时更改行尾所致。要检查签名，需要使用原始字节。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="694"/>
        <source>The signature is valid, and the key that made it speaks for the address this message says it is from.</source>
        <translation>签名有效，且生成该签名的密钥能够为该消息声称的发件地址作证。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="700"/>
        <source>The signatures that were checked are valid, but this message also carries parts no signature covers. Those parts could have been added or changed by anyone in the path, and the text shown may be one of them. See the Security tab for which parts are signed.</source>
        <translation>已检查的签名有效，但此消息还包含没有任何签名覆盖的部分。这些部分可能已被路径上的任何人添加或更改，而显示的文本可能就是其中之一。请查看“安全”选项卡以了解哪些部分已签名。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="708"/>
        <source>The signature itself is valid, but the key that made it does not speak for the address this message says it is from. That is what a signature moved from another message looks like, so it is worth checking who the signer is before trusting the contents.</source>
        <translation>签名本身有效，但生成该签名的密钥并不能为该消息声称的发件地址作证。这看起来就像是从另一条消息移过来的签名，因此在信任内容之前，值得检查签署人是谁。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="716"/>
        <source>The key that made this signature is not in your keyring, so nothing here can say whether the signature is genuine. Import the sender&apos;s key and verify again.</source>
        <translation>生成此签名的密钥不在您的密钥环中，因此这里无法判断签名是否真实。请导入发件人的密钥并重新验证。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="723"/>
        <source>The signature was made with a key that has expired, or the signature itself has. It may still be genuine; what cannot be confirmed is that the key was valid at the time it was used.</source>
        <translation>该签名是由已过期的密钥生成的，或者签名本身已过期。它仍可能是真实的；无法确认的是密钥在使用时是否有效。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="730"/>
        <source>The signature does not match the bytes it covers. Either the message was changed after it was signed, or the signature was not made for this message.</source>
        <translation>签名与其所覆盖的字节不匹配。要么消息在签名后被更改，要么该签名并非为此消息生成。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="738"/>
        <source>The signature matches the bytes it covers, but it was made with a key the sender&apos;s certificate does not authorize to sign. It cannot be relied on as the sender&apos;s signature.</source>
        <translation>签名与其覆盖的字节相符，但它是用发件人证书未授权签名的密钥生成的，不能将其视为发件人的签名。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="746"/>
        <source>The check could not be completed, so nothing is known about this signature either way. This is not a statement that the signature is bad.</source>
        <translation>检查无法完成，因此无法得知此签名的任何情况。这并不表示该签名是坏的。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="754"/>
        <source>This message claims to carry an OpenPGP signature, but its structure does not hold up well enough to check one.</source>
        <translation>此消息声称带有 OpenPGP 签名，但其结构不足以支撑对其进行检查。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="760"/>
        <source>The signatures in this message cover the encrypted data rather than the content you read. They confirm who encrypted the message, but say nothing about who wrote what is inside it.</source>
        <translation>此消息中的签名覆盖的是加密数据，而非您阅读的内容。它们确认了谁加密了消息，但并未说明谁撰写了其中的内容。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="768"/>
        <source>Not every signed part of this message was checked, so it cannot be called verified. A message with this many signatures is unusual.</source>
        <translation>此消息中并非每个已签名部分都经过了检查，因此不能称其为已验证。带有这么多签名的消息并不常见。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="779"/>
        <source>There was no signature in this message to check.</source>
        <translation>此消息中没有可检查的签名。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="831"/>
        <location filename="../EMailModule.cpp" line="1572"/>
        <source>**Note**: the signed part is not in canonical form, because its line endings are not CRLF. Something rewrote this message after it was signed, which is usually a program that changed line endings while saving or copying it. A signature cannot verify against these bytes, and importing the sender&apos;s key will not change that.</source>
        <translation>**注意**：签名部分不是规范形式，因为其行尾不是 CRLF。某些程序在签名后重写了此消息，通常是保存或复制时更改行尾的程序。签名无法针对这些字节进行验证，导入发送者的密钥也不会改变这一点。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="847"/>
        <source>Verify E-Mail</source>
        <translation>验证电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1767"/>
        <source>, an OpenPGP key</source>
        <translation>，一个 OpenPGP 密钥</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1770"/>
        <source>, not covered by the signature</source>
        <translation>，未被签名覆盖</translation>
    </message>
    <message>
        <source>in %1, but not encrypted to it: cannot read</source>
        <translation type="vanished">在 %1 中，但未加密给它：无法读取</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="891"/>
        <location filename="../EMailModule.cpp" line="938"/>
        <source>Decrypt E-Mail</source>
        <translation>解密电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="987"/>
        <location filename="../EMailModule.cpp" line="1028"/>
        <location filename="../EMailModule.cpp" line="1075"/>
        <location filename="../EMailModule.cpp" line="1100"/>
        <source>Sign E-Mail</source>
        <translation>签名电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1137"/>
        <location filename="../EMailModule.cpp" line="1185"/>
        <location filename="../EMailModule.cpp" line="1228"/>
        <location filename="../EMailModule.cpp" line="1253"/>
        <source>Encrypt E-Mail</source>
        <translation>加密电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1378"/>
        <location filename="../EMailModule.cpp" line="1407"/>
        <source>Encrypt and Sign E-Mail</source>
        <translation>加密并签名电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1473"/>
        <source>This message is not signed, so there is no signature to check. It was decrypted successfully.</source>
        <translation>此消息未签名，因此没有签名可检查。它已成功解密。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1477"/>
        <source>The decrypted content is not a MIME message, so there is no signature to check. It was decrypted successfully.</source>
        <translation>解密内容不是 MIME 消息，因此没有签名可检查。它已成功解密。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1545"/>
        <source>This message was decrypted. It carries no signature, so nothing here says who sent it.</source>
        <translation>此消息已解密。它没有携带签名，因此没有任何信息表明发送者是谁。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1551"/>
        <source>The signature was made inside the encryption and covers the whole message.</source>
        <translation>该签名在加密内部生成，并覆盖整条消息。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1596"/>
        <source>Decrypt and Verify E-Mail</source>
        <translation>解密并验证电子邮件</translation>
    </message>
    <message>
        <source>Save file</source>
        <translation type="vanished">保存文件</translation>
    </message>
    <message>
        <source>E-Mail Message (*.eml);;All Files (*)</source>
        <translation type="vanished">电子邮件消息 (*.eml);;所有文件 (*)</translation>
    </message>
    <message>
        <source>Warning</source>
        <translation type="vanished">警告</translation>
    </message>
    <message>
        <source>in %1, but not encrypted to it: they cannot read this message</source>
        <translation type="vanished">在 %1 中，但未加密给该接收者：其无法阅读此消息</translation>
    </message>
    <message>
        <source>encrypted to, but not listed in the headers</source>
        <translation type="vanished">已加密给该接收者，但未在消息头中列出</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1826"/>
        <source>the sender withheld this key ID</source>
        <translation>发送者未提供此密钥 ID</translation>
    </message>
    <message>
        <source>Cannot write file %1:
%2.</source>
        <translation type="vanished">无法写入文件 %1：
%2。</translation>
    </message>
    <message>
        <source>%1 is not an ordinary file, so it cannot be opened as a message.</source>
        <translation type="vanished">%1 不是普通文件，因此无法作为消息打开。</translation>
    </message>
    <message>
        <source>The file %1 is too large (%2) to be opened. The maximum allowed size is %3.</source>
        <translation type="vanished">文件 %1 太大（%2），无法打开。允许的最大大小为 %3。</translation>
    </message>
    <message>
        <source>Cannot read file%1:
%2.</source>
        <translation type="vanished">无法读取文件%1：
%2。</translation>
    </message>
    <message>
        <source>The file %1 is too large (%2 bytes) to be opened. The maximum allowed size is 1 MB.</source>
        <translation type="vanished">文件 %1 太大（%2 字节），无法打开。允许的最大大小为 1 MB。</translation>
    </message>
    <message>
        <source>Cannot read file %1:
%2.</source>
        <translation type="vanished">无法读取文件 %1：
%2。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1774"/>
        <source>File</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1793"/>
        <source>Encrypted to</source>
        <translation>加密至</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1806"/>
        <source>Not encrypted to</source>
        <translation>未加密至</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1808"/>
        <source>in %1: they cannot read this message</source>
        <translation>在 %1 中：对方无法阅读此消息</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1817"/>
        <source>not listed in the headers</source>
        <translation>未在消息头中列出</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1555"/>
        <source>This message was decrypted, but its signature could not be checked, so nothing here says who sent it.</source>
        <translation>此邮件已解密，但无法检查其签名，因此这里无法说明发件人是谁。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="233"/>
        <source>Address</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="239"/>
        <source>Also encrypted to your key</source>
        <translation>同时也加密至您的密钥</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="247"/>
        <source>key not usable: %1</source>
        <translation>密钥不可用：%1</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="249"/>
        <source>no key of yours for it can encrypt here</source>
        <translation>您名下没有可用于此处加密的密钥</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="252"/>
        <source>Not encrypted to your own key</source>
        <translation>未加密至您自己的密钥</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="255"/>
        <source>Reason</source>
        <translation>原因</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="280"/>
        <source>Signing Key</source>
        <translation>签名密钥</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="281"/>
        <source>It has no user ID for the From address %1</source>
        <translation>它没有与发件人地址 %1 对应的用户 ID</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="286"/>
        <source>Cannot Read It</source>
        <translation>无法阅读</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="298"/>
        <source>Not in To or Cc</source>
        <translation>不在收件人或抄送中</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="301"/>
        <source>Note</source>
        <translation>注意</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="302"/>
        <source>Every reader can see the key IDs a message is encrypted to.</source>
        <translation>每位读者都能看到邮件加密至哪些密钥 ID。</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="306"/>
        <source>Worth Checking</source>
        <translation>建议检查</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="481"/>
        <source>not in this key database</source>
        <translation>不在此密钥数据库中</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="484"/>
        <source>expired</source>
        <translation>已过期</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="486"/>
        <source>revoked</source>
        <translation>已吊销</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="488"/>
        <source>disabled</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="490"/>
        <source>cannot sign</source>
        <translation>无法签名</translation>
    </message>
    <message>
        <location filename="../EMailAccountModel.cpp" line="492"/>
        <source>no secret key</source>
        <translation>无私钥</translation>
    </message>
</context>
<context>
    <name>EMailPageView</name>
    <message>
        <location filename="../EMailPageView.cpp" line="3858"/>
        <source>Draft saved at %1</source>
        <translation>草稿已于 %1 保存</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3871"/>
        <source>Draft</source>
        <translation>草稿</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3876"/>
        <source>Reply to a message here</source>
        <translation>回复此处的一封邮件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3880"/>
        <source>Decrypted</source>
        <translation>已解密</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3899"/>
        <source>Mailbox</source>
        <translation>邮箱</translation>
    </message>
    <message>
        <source>separate several addresses with &quot;;&quot;</source>
        <translation type="vanished">用&quot;;&quot;分隔多个地址</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="631"/>
        <source>From:</source>
        <translation>发件人:</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="644"/>
        <source>Cc/Bcc</source>
        <translation>抄送/密送</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="665"/>
        <source>To:</source>
        <translation>收件人:</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="666"/>
        <source>Cc:</source>
        <translation>抄送:</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="667"/>
        <source>Bcc:</source>
        <translation>密送:</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="678"/>
        <source>Subject:</source>
        <translation>主题:</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="751"/>
        <source>Send...</source>
        <translation>发送...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="752"/>
        <source>Send this message through a configured mail account.</source>
        <translation>通过已配置的邮件账户发送此消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="777"/>
        <source>Save Draft to Mailbox</source>
        <translation>将草稿保存到邮箱</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="778"/>
        <source>Keep the message as it is now in the Drafts folder of a mail account, in place of the copy saved there before. The server stores what the message holds: encrypt it first to keep it unreadable there.</source>
        <translation>将消息当前的状态保存到某个邮件账户的“草稿”文件夹中，替换此前保存在那里的副本。服务器会存储消息中的内容：请先加密，以确保其在那里无法被读取。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="900"/>
        <location filename="../EMailPageView.cpp" line="1362"/>
        <source>Write your message here.</source>
        <translation>在此处撰写您的消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="759"/>
        <source>Add one or more files to this message. Files can also be dropped onto the message.</source>
        <translation>向此消息添加一个或多个文件。也可以将文件拖放到消息上。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1034"/>
        <source>Take the selected attachments out of this message.</source>
        <translation>从消息中移除选中的附件。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1022"/>
        <source>Write the selected attachments to a folder.</source>
        <translation>将选定的附件写入文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1025"/>
        <source>Write every attachment to a folder.</source>
        <translation>将所有附件写入文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1266"/>
        <source>This message is encrypted. Decrypt it before editing it.</source>
        <translation>此消息已加密。编辑前请先解密。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1270"/>
        <source>This message is encrypted and signed. Decrypt it, then remove the signature, before editing it.</source>
        <translation>此消息已加密并签名。编辑前请先解密，然后移除签名。</translation>
    </message>
    <message>
        <source>Raw Source</source>
        <translation type="vanished">原始源</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="604"/>
        <source>Separate several addresses with &quot;;&quot;</source>
        <translation>用&quot;;&quot;分隔多个地址</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="817"/>
        <location filename="../EMailPageView.cpp" line="982"/>
        <source>Attachments</source>
        <translation>附件</translation>
    </message>
    <message>
        <source>More attachment actions</source>
        <translation type="vanished">更多附件操作</translation>
    </message>
    <message>
        <source>Protected Message</source>
        <translation type="vanished">受保护消息</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4102"/>
        <source>These bytes are covered by a signature, or are ciphertext. Remove the signature, or decrypt the message, before editing its source.</source>
        <translation>这些字节受签名保护，或是密文。编辑其源前，请先移除签名或解密消息。</translation>
    </message>
    <message>
        <source>Stop Editing</source>
        <translation type="vanished">停止编辑</translation>
    </message>
    <message>
        <source>Edit Raw Source</source>
        <translation type="vanished">编辑原始源</translation>
    </message>
    <message>
        <source>You are editing the raw message source. What you type here is the document.</source>
        <translation type="vanished">您正在编辑原始消息源。您在此输入的内容就是文档。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4099"/>
        <source>This message is locked for inspection. Its source cannot be edited.</source>
        <translation>此消息已锁定以供检查。无法编辑其源。</translation>
    </message>
    <message>
        <source>Read-only. Unlock to edit the message source directly.</source>
        <translation type="vanished">只读。解锁后可直接编辑消息源。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1798"/>
        <source>untitled.eml</source>
        <translation>未命名.eml</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1832"/>
        <location filename="../EMailPageView.cpp" line="1881"/>
        <source>This message is encrypted</source>
        <translation>此消息已加密</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1860"/>
        <location filename="../EMailPageView.cpp" line="2747"/>
        <location filename="../EMailPageView.cpp" line="2758"/>
        <source>Decrypt</source>
        <translation>解密</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1880"/>
        <source>This message is encrypted and signed</source>
        <translation>此消息已加密并签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1904"/>
        <source>The recipients are not named in the headers.</source>
        <translation>邮件头中未指明接收者。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1905"/>
        <source>Addressed to %1</source>
        <translation>收件人：%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1972"/>
        <source>You hold the private key for %1, so this message can be opened here.</source>
        <translation>您持有 %1 的私钥，因此可以在此处打开此消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1975"/>
        <source>You hold private keys for %1, so this message can be opened here.</source>
        <translation>您持有 %1 的私钥，因此可以在此处打开此消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1984"/>
        <source>This message is encrypted to keys you do not hold the private half of, so it cannot be opened on this computer.</source>
        <translation>此消息加密到的密钥，您并不持有对应的私钥，因此无法在此计算机上打开。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1992"/>
        <source>Some recipients of this message were deliberately not named, so there is no way to tell whether you can open it until you try.</source>
        <translation>此消息的部分接收者被故意未指明，因此在尝试之前无法判断您能否打开它。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1995"/>
        <source>The recipients of this message cannot be read, so there is no way to tell whether you can open it until you try.</source>
        <translation>此消息的接收者无法读取，因此尝试之前无法判断您能否打开它。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2033"/>
        <source>The recipients are not named, so there is no way to tell whether you can open this until you try.</source>
        <translation>未列出接收者，因此只有尝试后才能知道您能否打开此消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2067"/>
        <source>attach a public key</source>
        <translation>附加公钥</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2088"/>
        <source>add text to this message</source>
        <translation>向此消息添加文本</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2105"/>
        <source>Message Locked</source>
        <translation>消息已锁定</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2106"/>
        <source>This message is open for inspection only, so it is not possible to %1.</source>
        <translation>此消息仅供查看，因此无法%1。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2115"/>
        <source>Message Is Encrypted</source>
        <translation>消息已加密</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2116"/>
        <source>Decrypt this message before trying to %1.</source>
        <translation>请先解密此消息，再尝试%1。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2124"/>
        <source>Message Is Signed</source>
        <translation>消息已签名</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailPageView.cpp" line="3801"/>
        <source>Saved %n file(s).</source>
        <translation>
            <numerusform>已保存 %n 个文件。</numerusform>
        </translation>
    </message>
    <message>
        <source>In %1</source>
        <translation type="vanished">在 %1 中</translation>
    </message>
    <message>
        <source>Draft saved in %1 at %2</source>
        <translation type="vanished">草稿已于 %2 保存到 %1</translation>
    </message>
    <message>
        <source>Draft in %1</source>
        <translation type="vanished">%1 中的草稿</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3869"/>
        <source>Show in Mailbox</source>
        <translation>在邮箱中显示</translation>
    </message>
    <message>
        <source>Reply to a message in %1</source>
        <translation type="vanished">回复 %1 中的消息</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3875"/>
        <source>Show the Original</source>
        <translation>显示原始邮件</translation>
    </message>
    <message>
        <source>Decrypted from %1</source>
        <translation type="vanished">已从 %1 解密</translation>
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
        <translation>保持打开</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3964"/>
        <location filename="../EMailPageView.cpp" line="3973"/>
        <location filename="../EMailPageView.cpp" line="3993"/>
        <source>Draft Not Saved</source>
        <translation>草稿未保存</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3965"/>
        <source>No password is stored for %1. Set one in Settings, under Mail Accounts.</source>
        <translation>未为 %1 存储密码。请在“设置”中的“邮件账户”下设置密码。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3974"/>
        <source>The message could not be assembled.</source>
        <translation>无法组装该消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4013"/>
        <source>the earlier copy is marked deleted</source>
        <translation>较早的副本已标记为删除</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4015"/>
        <source>the earlier copy was kept</source>
        <translation>较早的副本已保留</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4074"/>
        <source>Cannot Save</source>
        <translation>无法保存</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4075"/>
        <source>This message could not be assembled from what is in the window, most often because an attachment could not be encoded. Saving now would write an older version of it, so nothing was saved. Your changes are still here.</source>
        <translation>无法根据窗口中的内容组装此消息，最常见的原因是某个附件无法编码。现在保存会写入此消息的旧版本，因此没有保存任何内容。你的更改仍保留在这里。</translation>
    </message>
    <message>
        <source>This is a draft you are still writing, not a message that was received, so there is nothing here to act on yet.</source>
        <translation type="vanished">这是您仍在撰写的草稿，不是已收到的邮件，因此目前没有可操作的内容。</translation>
    </message>
    <message>
        <source>This message cannot be edited anyway: it is signed or encrypted, so it is already protected from being rewritten.</source>
        <translation type="vanished">此邮件无论如何都无法编辑：它已签名或加密，因此已受到保护，无法被重写。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2474"/>
        <source>No mail account is set up yet. Add one in Settings, under Mail Accounts, and this message can be sent.</source>
        <translation>尚未设置邮件账户。请在“设置”的“邮件账户”下添加一个账户，然后即可发送此邮件。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2477"/>
        <source>Fill in who this message is from.</source>
        <translation>请填写此邮件的发件人。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2479"/>
        <source>The From address does not look like an e-mail address.</source>
        <translation>发件人地址看起来不像电子邮件地址。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2481"/>
        <source>Add at least one recipient.</source>
        <translation>请至少添加一个收件人。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2483"/>
        <source>Give this message a subject.</source>
        <translation>请为此邮件填写主题。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2492"/>
        <source>This does not look like an e-mail address: %1</source>
        <translation>这看起来不像电子邮件地址：%1</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="124"/>
        <source>Encrypted</source>
        <translation>已加密</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="162"/>
        <source>Signing key not authorized</source>
        <translation>签名密钥未获授权</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="169"/>
        <source>Signature could not be checked</source>
        <translation>无法检查签名</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="173"/>
        <source>Malformed OpenPGP structure</source>
        <translation>OpenPGP 结构格式错误</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="183"/>
        <source>Not signed or encrypted</source>
        <translation>既未签名也未加密</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2712"/>
        <source>This message is locked for inspection.</source>
        <translation>此邮件已锁定，仅供查看。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2727"/>
        <source>Sign...</source>
        <translation>签名...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2728"/>
        <source>Encrypt...</source>
        <translation>加密...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2729"/>
        <source>Encrypt and Sign...</source>
        <translation>加密并签名...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2733"/>
        <source>Verify Signature</source>
        <translation>验证签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2734"/>
        <source>Signature Details...</source>
        <translation>签名详情...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2738"/>
        <source>Sign Again With Another Key...</source>
        <translation>使用另一密钥重新签名...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2739"/>
        <location filename="../EMailPageView.cpp" line="2764"/>
        <source>Remove Signature...</source>
        <translation>移除签名...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2748"/>
        <location filename="../EMailPageView.cpp" line="2757"/>
        <source>Decrypt and Verify</source>
        <translation>解密并验证</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2750"/>
        <source>Encryption Details...</source>
        <translation>加密详情...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="766"/>
        <location filename="../EMailPageView.cpp" line="2760"/>
        <source>Details...</source>
        <translation>详情...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="610"/>
        <source>%1.

Blind recipients are never written into the message: a Bcc header would tell every recipient who was blind-copied. They are not saved with the file, and they do not choose encryption keys.

An encrypted message lists the key ID of every key it was encrypted to, where every recipient can read it. Encrypting to a blind recipient&apos;s key therefore reveals that they received it.</source>
        <translation>%1。

密送收件人绝不会被写入消息：Bcc 标头会告诉每位收件人谁被密送。它们不会随文件一起保存，也不会参与选择加密密钥。

加密消息会列出其加密时使用的每个密钥的密钥 ID，而每位收件人都能读到这些信息。因此，使用密送收件人的密钥进行加密会暴露他们收到了该消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2265"/>
        <source>Restart to Show Preview</source>
        <translation>重启以显示预览</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2267"/>
        <source>The message preview was just installed. Restart GpgFrontend to use it.</source>
        <translation>消息预览刚刚安装完成。请重启 GpgFrontend 以使用它。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2272"/>
        <source>Show Preview</source>
        <translation>显示预览</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2774"/>
        <source>Decrypt this message first.</source>
        <translation>请先解密此消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2783"/>
        <source>What Is Wrong With This Message?</source>
        <translation>此消息有什么问题？</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2787"/>
        <source>Try to Verify Anyway</source>
        <translation>仍然尝试验证</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2788"/>
        <source>Try to Decrypt Anyway</source>
        <translation>仍然尝试解密</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2803"/>
        <source>Signature Not Reachable</source>
        <translation>无法获取签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2804"/>
        <source>The signature is inside the encrypted part of this message. Decrypt it first.</source>
        <translation>签名位于此消息的加密部分中。请先解密。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2808"/>
        <source>Nothing to Remove</source>
        <translation>没有可移除的内容</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2809"/>
        <source>This message carries no signature.</source>
        <translation>此消息不包含签名。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2813"/>
        <source>Cannot Remove the Signature</source>
        <translation>无法移除签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2814"/>
        <source>This message does not follow RFC 3156 closely enough to take its signature off safely. Edit the raw source instead.</source>
        <translation>此消息未严格遵循 RFC 3156，无法安全地移除其签名。请改为编辑原始源。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2822"/>
        <source>Remove Signature</source>
        <translation>移除签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2823"/>
        <source>Remove the signature from this message?

The signature is discarded and the message becomes an ordinary, unsigned one. The message itself is kept exactly as it is. This cannot be undone.</source>
        <translation>从该消息中移除签名？

签名将被丢弃，消息将变为普通的未签名消息。消息本身将保持原样。此操作无法撤销。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2943"/>
        <source>signed</source>
        <translation>已签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2969"/>
        <source>unsigned</source>
        <translation>未签名</translation>
    </message>
    <message>
        <source>Cannot send</source>
        <translation type="vanished">无法发送</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3214"/>
        <source>This message needs a sender and at least one recipient before it can be sent.</source>
        <translation>此消息需要发件人和至少一个接收者才能发送。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <source>Message</source>
        <translation type="vanished">消息</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="470"/>
        <source>Structure</source>
        <translation>结构</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="469"/>
        <source>Security</source>
        <translation>安全性</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="450"/>
        <source>Message Details</source>
        <translation>消息详情</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="471"/>
        <source>Headers</source>
        <translation>邮件头</translation>
    </message>
    <message>
        <source>%1.

Blind recipients are never written into the message: a Bcc header would tell every recipient who was blind-copied. They are used to choose encryption recipients and are not saved with the file.</source>
        <translation type="vanished">%1。

密件接收者永远不会写入消息中：Bcc 头会告诉每个接收者谁被密件抄送。它们用于选择加密接收者，并且不会随文件保存。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="649"/>
        <source>Show carbon copy and blind carbon copy (%1)</source>
        <translation>显示抄送和密件抄送 (%1)</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="720"/>
        <source>%1 (%2)</source>
        <translation>%1 (%2)</translation>
    </message>
    <message>
        <source>Show the message</source>
        <translation type="vanished">显示消息</translation>
    </message>
    <message>
        <source>Show the raw document</source>
        <translation type="vanished">显示原始文档</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="740"/>
        <source>Reply</source>
        <translation>回复</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="741"/>
        <source>Write a reply to the sender.</source>
        <translation>向发件人写回复。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="744"/>
        <source>Reply All</source>
        <translation>全部回复</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="745"/>
        <source>Write a reply to the sender and everyone else who was addressed. Blind recipients are not included.</source>
        <translation>向发件人及所有收件人写回复。不包括密送接收者。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="748"/>
        <source>Forward</source>
        <translation>转发</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="749"/>
        <source>Pass this message on, with its attachments.</source>
        <translation>将此消息连同附件转发。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="771"/>
        <location filename="../EMailPageView.cpp" line="852"/>
        <source>Read-only</source>
        <translation>只读</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="772"/>
        <source>Lock this message so it cannot be edited or rewritten. Reply and Forward still work and produce new messages.</source>
        <translation>锁定此消息，使其无法编辑或重写。回复和转发仍然有效，并生成新消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="767"/>
        <source>Show what is known about this message: its signatures, its structure and its headers.</source>
        <translation>显示此消息的已知信息：其签名、结构和邮件头。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Size</source>
        <translation>大小</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Signed</source>
        <translation>已签名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1003"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="758"/>
        <source>Attach File...</source>
        <translation>附加文件...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1032"/>
        <location filename="../EMailPageView.cpp" line="3521"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1020"/>
        <location filename="../EMailPageView.cpp" line="3508"/>
        <source>Save...</source>
        <translation>保存...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1024"/>
        <source>Save All...</source>
        <translation>全部保存...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1257"/>
        <source>This message is open for inspection only. It cannot be edited or rewritten; Reply and Forward still work, and produce new messages.</source>
        <translation>此消息仅供查看。无法编辑或重写；回复和转发仍然有效，并会生成新消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1277"/>
        <source>This message is signed. Remove the signature before editing it. An edit under a signature reads as a forgery.</source>
        <translation>此消息已签名。编辑前请移除签名。在签名下进行编辑会被视为伪造。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1300"/>
        <source>This message was written in HTML. It is shown as its source rather than rendered: nothing here loads images or follows links.</source>
        <translation>此消息以 HTML 编写。显示的是其源代码而非渲染结果：此处不会加载图片或打开链接。</translation>
    </message>
    <message>
        <source>Read-only. These bytes are protected. Remove the signature, or decrypt the message, to edit them.</source>
        <translation type="vanished">只读。这些字节受保护。要编辑它们，请移除签名或解密消息。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1630"/>
        <source>This message could not be assembled for inspection, so there is nothing to show here. The message itself is unchanged.</source>
        <translation>无法组装此消息以供检查，因此这里没有可显示的内容。消息本身未更改。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1749"/>
        <source>Cannot Reply</source>
        <translation>无法回复</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1751"/>
        <source>Cannot Reply to All</source>
        <translation>无法全部回复</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1755"/>
        <source>Cannot Forward</source>
        <translation>无法转发</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1762"/>
        <source>

This message itself has not been changed.</source>
        <translation>

此消息本身未更改。</translation>
    </message>
    <message>
        <source>A new message cannot be opened from here, because this view is not inside a window that holds tabs.</source>
        <translation type="vanished">无法从此处打开新消息，因为此视图不在包含标签页的窗口中。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1785"/>
        <source>The new message could not be assembled. This usually means a part of the original could not be re-encoded, most often an attachment.</source>
        <translation>无法组装新消息。这通常意味着原始消息的某个部分无法重新编码，最常见的是附件。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1815"/>
        <source>A tab for the new message could not be opened.</source>
        <translation>无法为新消息打开标签页。</translation>
    </message>
    <message>
        <source>The new tab opened, but it is not showing a message view, so there is nowhere to put the reply. The tab can be closed.</source>
        <translation type="vanished">新标签页已打开，但未显示消息视图，因此无处放置回复。可以关闭该标签页。</translation>
    </message>
    <message>
        <source>The recipients are not named, so whether you can open this cannot be told until you try.</source>
        <translation type="vanished">未列出接收者，因此能否打开此消息只有尝试后才能知道。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2050"/>
        <source>You do not hold a private key for any of these addresses. Unless the message was also encrypted to a key that is not named here, it cannot be opened on this computer.</source>
        <translation>您不持有这些地址中任何一个的私钥。除非消息还加密到了此处未列出的密钥，否则无法在这台计算机上打开。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2059"/>
        <source>You hold the private key for %1.</source>
        <translation>您持有 %1 的私钥。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2060"/>
        <source>You hold private keys for %1.</source>
        <translation>您持有 %1 的多个私钥。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2125"/>
        <source>This message is signed, so it cannot be changed: an edit under a signature reads as a forgery.

Remove the signature and make it an ordinary message?</source>
        <translation>此消息已签名，因此无法更改：在签名下进行编辑会被视为伪造。

是否移除签名并将其变为普通消息？</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="131"/>
        <source>Encrypted, signature not checked</source>
        <translation>已加密，未检查签名</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="133"/>
        <source>Signature not checked</source>
        <translation>签名未检查</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="137"/>
        <source>Encrypted, signature verified</source>
        <translation>已加密，签名已验证</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="139"/>
        <source>Signature verified</source>
        <translation>签名已验证</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="144"/>
        <source>Only partly signed</source>
        <translation>仅部分已签名</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="147"/>
        <source>Signed by a different address</source>
        <translation>由不同的地址签名</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="151"/>
        <source>Signature or key expired</source>
        <translation>签名或密钥已过期</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="155"/>
        <source>Signed by an unknown key</source>
        <translation>由未知密钥签名</translation>
    </message>
    <message>
        <location filename="../EMailViewLayout.cpp" line="159"/>
        <source>Bad signature</source>
        <translation>签名无效</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2946"/>
        <source>signed, not checked</source>
        <translation>已签名，未检查</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2951"/>
        <source>signed, could not be checked</source>
        <translation>已签名，无法检查</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2957"/>
        <source>signature not good</source>
        <translation>签名不正确</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2985"/>
        <source>Some parts are outside the signed section of this message. They are not covered by the signature and could have been added by anyone.</source>
        <translation>此消息的某些部分位于签名部分之外。它们不受签名保护，任何人都可能添加。</translation>
    </message>
    <message>
        <source>1 attachment</source>
        <translation type="vanished">1 个附件</translation>
    </message>
    <message>
        <source>%1 attachments</source>
        <translation type="vanished">%1 个附件</translation>
    </message>
    <message>
        <source>E-Mail Message (*.eml);;All Files (*)</source>
        <translation type="vanished">电子邮件 (*.eml);;所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3213"/>
        <source>Cannot Send</source>
        <translation>无法发送</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3371"/>
        <location filename="../EMailPageView.cpp" line="3438"/>
        <source>Attach Files</source>
        <translation>添加附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3401"/>
        <source>%1 is a folder</source>
        <translation>%1 是一个文件夹</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3402"/>
        <source>%1 is not an ordinary file</source>
        <translation>%1 不是普通文件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3407"/>
        <source>%1 is too large (%2); the most that can be attached is %3</source>
        <translation>%1 太大（%2）；最多可附加 %3</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3413"/>
        <source>%1: %2</source>
        <translation>%1：%2</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3440"/>
        <source>Nothing was attached:

%1</source>
        <translation>未附加任何内容：

%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3441"/>
        <source>These were not attached:

%1</source>
        <translation>以下文件未附加：

%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1018"/>
        <location filename="../EMailPageView.cpp" line="3507"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="818"/>
        <source>Open, save and manage attachments</source>
        <translation>打开、保存和管理附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="838"/>
        <source>More</source>
        <translation>更多</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="839"/>
        <source>More actions for this message</source>
        <translation>此邮件的更多操作</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="854"/>
        <source>This message is open for inspection only. Turn it off in More.</source>
        <translation>此邮件仅供检查。可在“更多”中关闭。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1295"/>
        <source>This message was written in HTML and is shown formatted. Nothing is loaded from the internet: pictures from the web stay blank, and links ask before they open.</source>
        <translation>此邮件以 HTML 编写，现以格式化形式显示。不会从互联网加载任何内容：网络图片保持空白，链接在打开前会先询问。</translation>
    </message>
    <message>
        <source>Restart to Show Formatted</source>
        <translation type="vanished">重启以显示格式化视图</translation>
    </message>
    <message>
        <source>The formatted view was just installed. Restart GpgFrontend to use it.</source>
        <translation type="vanished">格式化视图刚刚安装完成。请重启 GpgFrontend 以使用它。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2271"/>
        <source>Show Source</source>
        <translation>显示源代码</translation>
    </message>
    <message>
        <source>Show Formatted</source>
        <translation type="vanished">显示格式化视图</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3029"/>
        <source>%1 · %2 · %3</source>
        <translation>%1 · %2 · %3</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3035"/>
        <source>%1 files · %2</source>
        <translation>%1 个文件 · %2</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3079"/>
        <source>Collapse</source>
        <translation>收起</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3079"/>
        <source>Expand</source>
        <translation>展开</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3080"/>
        <source>Show only the summary</source>
        <translation>仅显示摘要</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3081"/>
        <source>Show every attachment</source>
        <translation>显示所有附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3516"/>
        <source>Import Key</source>
        <translation>导入密钥</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3520"/>
        <source>Copy Name</source>
        <translation>复制名称</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3593"/>
        <location filename="../EMailPageView.cpp" line="3608"/>
        <location filename="../EMailPageView.cpp" line="3623"/>
        <location filename="../EMailPageView.cpp" line="3631"/>
        <source>Open Attachment</source>
        <translation>打开附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3594"/>
        <source>%1 is not a kind of file this program will open for you, because opening it would mean running it or handing it to something that might.

Save it instead, and open it yourself if you are sure of where it came from.</source>
        <translation>%1 不是本程序会为您打开的文件类型，因为打开它可能意味着运行它或将其交给可能运行它的程序。

请改为保存它，如果您确定其来源，再自行打开。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3609"/>
        <source>A temporary folder to open %1 from could not be created.</source>
        <translation>无法创建用于打开 %1 的临时文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3624"/>
        <source>%1 could not be written out to be opened.</source>
        <translation>无法写出 %1 以将其打开。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3632"/>
        <source>Nothing on this system is registered to open %1.</source>
        <translation>此系统上没有注册可打开 %1 的程序。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3662"/>
        <source>Remove Attachment</source>
        <translation>移除附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3663"/>
        <source>Take out of this message:

%1

This message came from somewhere else, so unless these have been saved already this is the only copy. Removing them cannot be undone.</source>
        <translation>从这封邮件中取出：

%1

这封邮件来自其他地方，因此除非这些文件已保存，否则这是唯一的副本。移除操作无法撤销。</translation>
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
        <translation>已保存。该文件夹中已有一些名称被占用，因此这些文件以不同的名称写入：

%1</translation>
    </message>
    <message>
        <source>Saved 1 file.</source>
        <translation type="vanished">已保存 1 个文件。</translation>
    </message>
    <message>
        <source>Saved %1 files.</source>
        <translation type="vanished">已保存 %1 个文件。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3742"/>
        <location filename="../EMailPageView.cpp" line="3751"/>
        <source>Save Attachment</source>
        <translation>保存附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3752"/>
        <source>Cannot write %1.</source>
        <translation>无法写入 %1。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3758"/>
        <location filename="../EMailPageView.cpp" line="3775"/>
        <location filename="../EMailPageView.cpp" line="3793"/>
        <source>Save Attachments</source>
        <translation>保存附件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="3776"/>
        <source>Could not write: %1</source>
        <translation>无法写入：%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2412"/>
        <source>The Key ToolBox shows another key database. Switch back to it and try again.</source>
        <translation>密钥工具箱显示的是另一个密钥数据库。请切换回来后重试。</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailPageView.cpp" line="2419"/>
        <location filename="../EMailPageView.cpp" line="2425"/>
        <source>%n key(s) selected.</source>
        <translation>
            <numerusform>已选择 %n 个密钥。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2420"/>
        <source>No usable key was found for: %1</source>
        <translation>未找到可用的密钥：%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="656"/>
        <location filename="../EMailPageView.cpp" line="2411"/>
        <location filename="../EMailPageView.cpp" line="2418"/>
        <source>Select Keys</source>
        <translation>选择密钥</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="659"/>
        <source>Tick the keys of the sender and the recipients (From, To and Cc) in the Key ToolBox, ready for Encrypt.</source>
        <translation>在密钥工具箱中勾选发件人和收件人（发件人、收件人和抄送）的密钥，以便加密。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="570"/>
        <source>Choose who this message is from</source>
        <translation>选择此邮件的发件人</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2407"/>
        <source>The signing key chosen for this address cannot be used here: %1. Choose another key when signing, or change it in the account settings.</source>
        <translation>为此地址选择的签名密钥无法在此使用：%1。签名时请选择其他密钥，或在账户设置中更改。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2418"/>
        <source>The signing key for this address expires on %1. Extend its expiry date before then to keep signing with it.</source>
        <translation>此地址的签名密钥将于 %1 到期。请在此之前延长其到期日期，以便继续使用它签名。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2425"/>
        <source>This account also encrypts to your own key, but no key of yours for this address can be encrypted to here. You will not be able to read what you send.</source>
        <translation>此账户还会加密给您自己的密钥，但此地址下没有您的密钥可在此用于加密。您将无法读取自己发送的内容。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2450"/>
        <source>No mail account is set up</source>
        <translation>未设置邮件账户</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2464"/>
        <source>alias</source>
        <translation>别名</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2466"/>
        <source>on your key</source>
        <translation>在您的密钥上</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2469"/>
        <source>no key</source>
        <translation>无密钥</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="2472"/>
        <source>key not usable: %1</source>
        <translation>密钥不可用：%1</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4072"/>
        <source>This message answers or forwards encrypted mail, or was encrypted itself, and is not encrypted now. A draft is kept on the mail server as it is, so it was not saved there. Encrypt it first (Operations menu), or save it to a file.</source>
        <translation>此邮件是对加密邮件的回复或转发，或者本身曾是加密邮件，而现在未加密。草稿会按原样保存在邮件服务器上，因此没有保存到那里。请先加密（“操作”菜单），或将其保存到文件。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4179"/>
        <source>Save Message</source>
        <translation>保存邮件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4185"/>
        <source>Save this message</source>
        <translation>保存此邮件</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4188"/>
        <source>A draft in the mailbox can be opened again from the Drafts folder on any device. A file stays on this computer.</source>
        <translation>邮箱中的草稿可在任何设备上从“草稿”文件夹再次打开。文件则保留在本计算机上。</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4198"/>
        <source>As a draft in the mailbox of %1</source>
        <translation>作为 %1 邮箱中的草稿</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="4201"/>
        <source>As an .eml file...</source>
        <translation>作为 .eml 文件...</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1370"/>
        <source>Leave empty to use the signing key or your default account</source>
        <translation>留空则使用签名密钥或默认账户</translation>
    </message>
    <message>
        <location filename="../EMailPageView.cpp" line="1374"/>
        <source>Leave empty to use the encryption keys. Separate several with &quot;;&quot;</source>
        <translation>留空则使用加密密钥。多个密钥请用“;”分隔</translation>
    </message>
</context>
<context>
    <name>EMailSecurityView</name>
    <message>
        <location filename="../EMailSecurityView.cpp" line="76"/>
        <source>usable</source>
        <translation>可用</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="78"/>
        <source>expiring soon</source>
        <translation>即将过期</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="80"/>
        <source>expired</source>
        <translation>已过期</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="82"/>
        <source>revoked</source>
        <translation>已吊销</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="84"/>
        <source>disabled</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="86"/>
        <location filename="../EMailSecurityView.cpp" line="116"/>
        <source>unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="94"/>
        <source>valid</source>
        <translation>有效</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="96"/>
        <source>valid, with issues</source>
        <translation>有效，但存在问题</translation>
    </message>
    <message>
        <source>valid, key not fully trusted</source>
        <translation type="vanished">有效，密钥未完全信任</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="101"/>
        <source>invalid</source>
        <translation>无效</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="103"/>
        <source>public key missing</source>
        <translation>公钥缺失</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="105"/>
        <source>signing key revoked</source>
        <translation>签名密钥已吊销</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="108"/>
        <source>signature expired</source>
        <translation>签名已过期</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="110"/>
        <source>signing key expired</source>
        <translation>签名密钥已过期</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="113"/>
        <source>signing key not authorized to sign</source>
        <translation>签名密钥未获签名授权</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="130"/>
        <source>bad signature: signing key revoked</source>
        <translation>无效签名：签名密钥已吊销</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="132"/>
        <source>BAD signature: it does not match these bytes</source>
        <translation>签名错误：与这些字节不匹配</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="136"/>
        <source>not accepted: the signing key is not authorized to sign by its certificate</source>
        <translation>不予接受：证书未授权该签名密钥进行签名</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="141"/>
        <source>valid, but signed by another address</source>
        <translation>有效，但由其他地址签名</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="189"/>
        <source>Item</source>
        <translation>项目</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="189"/>
        <source>Detail</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="204"/>
        <location filename="../EMailSecurityView.cpp" line="232"/>
        <source>No message is open.</source>
        <translation>未打开任何消息。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="272"/>
        <source>Copy Value</source>
        <translation>复制值</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="277"/>
        <source>Copy Fingerprint</source>
        <translation>复制指纹</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="284"/>
        <source>Copy Address</source>
        <translation>复制地址</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="290"/>
        <source>Import the Key in This Message</source>
        <translation>导入此消息中的密钥</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="306"/>
        <source>Verify Signatures</source>
        <translation>验证签名</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="307"/>
        <source>Verify Again</source>
        <translation>重新验证</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="362"/>
        <source>Signatures</source>
        <translation>签名</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="366"/>
        <source>Signature %1</source>
        <translation>签名 %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="369"/>
        <source>covers %1</source>
        <translation>涵盖 %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="370"/>
        <source>covers %1, nested %2 deep</source>
        <translation>涵盖 %1，嵌套 %2 层</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="383"/>
        <source>Result</source>
        <translation>结果</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="394"/>
        <source>this section is signed, but nothing has verified it yet</source>
        <translation>此部分已签名，但尚未验证</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="395"/>
        <source>this section is signed, but verifying it produced no result: the signing key may not be in your keyring</source>
        <translation>此部分已签名，但验证未产生结果：签名密钥可能不在您的密钥环中</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="403"/>
        <source>Unknown signer</source>
        <translation>未知签署人</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="418"/>
        <source>Different address</source>
        <translation>地址不同</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="421"/>
        <source>the signature is valid, but the key belongs to %1 while this message says it is from %2. A valid signature says who signed the bytes, not who sent the message.</source>
        <translation>签名有效，但密钥属于 %1，而此消息声称来自 %2。有效签名说明的是谁签署了字节，而不是谁发送了消息。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="437"/>
        <source>Public key algorithm</source>
        <translation>公钥算法</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="438"/>
        <source>Signed at</source>
        <translation>签名时间</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="444"/>
        <source>Declared hash (micalg)</source>
        <translation>声明哈希 (micalg)</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="445"/>
        <source>Signature hash</source>
        <translation>签名哈希</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="449"/>
        <source>Hash mismatch</source>
        <translation>哈希不匹配</translation>
    </message>
    <message>
        <source>the message declares %1 but the signature used %2</source>
        <translation type="vanished">消息声明为 %1，但签名使用了 %2</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="458"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="470"/>
        <source>Recipients</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="477"/>
        <source>addressed and encrypted to</source>
        <translation>收件人为并加密给</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="507"/>
        <source>the sender chose not to record who this recipient is</source>
        <translation>发件人选择不记录此接收者的身份</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailSecurityView.cpp" line="563"/>
        <source>%n key(s)</source>
        <translation>
            <numerusform>%n 个密钥</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="683"/>
        <source>This message claims to use OpenPGP, but its structure does not follow RFC 3156.</source>
        <translation>此消息声称使用 OpenPGP，但其结构不符合 RFC 3156。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="725"/>
        <source>There is nothing further to report about this message.</source>
        <translation>关于此消息没有更多可报告的信息。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="496"/>
        <source>Key %1</source>
        <translation>密钥 %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="98"/>
        <source>valid, but key not fully trusted</source>
        <translation>有效，但密钥未被完全信任</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="451"/>
        <source>the message declares %1, but the signature used %2</source>
        <translation>消息声称使用 %1，但签名使用的是 %2</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="487"/>
        <source>in %1, but not encrypted to it: they cannot read this message</source>
        <translation>位于 %1 中，但未加密至其：他们无法阅读此消息</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="499"/>
        <source>encrypted to, but not in the visible headers</source>
        <translation>已加密给，但不在可见邮件头中</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="504"/>
        <source>Hidden recipient</source>
        <translation>隐藏接收者</translation>
    </message>
    <message>
        <source>the sender chose not to record who this is</source>
        <translation type="vanished">发件人选择不记录其身份</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="259"/>
        <location filename="../EMailSecurityView.cpp" line="262"/>
        <location filename="../EMailSecurityView.cpp" line="436"/>
        <location filename="../EMailSecurityView.cpp" line="514"/>
        <location filename="../EMailSecurityView.cpp" line="584"/>
        <source>Fingerprint</source>
        <translation>指纹</translation>
    </message>
    <message>
        <source>in %1, but not encrypted to it: they cannot read this</source>
        <translation type="vanished">在 %1 中，但未对其加密：他们无法读取</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="521"/>
        <location filename="../EMailSecurityView.cpp" line="614"/>
        <source>Note</source>
        <translation>注意</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="523"/>
        <source>the engine reported the primary key rather than the encryption subkey actually used</source>
        <translation>引擎报告的是主密钥，而非实际使用的加密子密钥</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="534"/>
        <source>Keys for these addresses</source>
        <translation>这些地址对应的密钥</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="553"/>
        <source>no key found</source>
        <translation>未找到密钥</translation>
    </message>
    <message>
        <source>1 key</source>
        <translation type="vanished">1 个密钥</translation>
    </message>
    <message>
        <source>%1 keys</source>
        <translation type="vanished">%1 个密钥</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="578"/>
        <source>key is %1</source>
        <translation>密钥为 %1</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="595"/>
        <source>Identity</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="599"/>
        <source>this address is on a REVOKED user ID of the key</source>
        <translation>此地址位于该密钥的已吊销用户 ID 上</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="603"/>
        <source>this address is the key&apos;s primary user ID</source>
        <translation>此地址是密钥的主用户 ID</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="608"/>
        <source>this address is a secondary user ID of the key</source>
        <translation>此地址是密钥的次要用户 ID</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="615"/>
        <source>this key cannot be used for encryption</source>
        <translation>此密钥不能用于加密</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="628"/>
        <source>What stands out</source>
        <translation>突出之处</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="668"/>
        <source>This message is not signed or encrypted.</source>
        <translation>此消息既未签名也未加密。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="671"/>
        <source>This message carries a signature.</source>
        <translation>此消息带有签名。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="674"/>
        <source>This message is encrypted.</source>
        <translation>此消息已加密。</translation>
    </message>
    <message>
        <location filename="../EMailSecurityView.cpp" line="678"/>
        <source>This message is encrypted and carries a signature.</source>
        <translation>此消息已加密并带有签名。</translation>
    </message>
    <message>
        <source>This message claims to use OpenPGP but its structure does not follow RFC 3156.</source>
        <translation type="vanished">此消息声称使用 OpenPGP，但其结构不符合 RFC 3156。</translation>
    </message>
</context>
<context>
    <name>EMailSendDialog</name>
    <message>
        <location filename="../EMailSendDialog.cpp" line="537"/>
        <source>%1 is not this account&apos;s address: the server may refuse it, or the recipient may take it for forged.</source>
        <translation>%1 不是此账户的地址：服务器可能拒绝发送，收件人也可能将其视为伪造。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="83"/>
        <source>Send message</source>
        <translation>发送消息</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="170"/>
        <source>(no subject)</source>
        <translation>（无主题）</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="175"/>
        <source>Ready to send. Nothing has left this computer yet.</source>
        <translation>准备发送。尚未有任何数据离开这台计算机。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="194"/>
        <source>Message</source>
        <translation>正文</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="208"/>
        <source>From</source>
        <translation>发件人</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="214"/>
        <source>To</source>
        <translation>接收者</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="215"/>
        <source>No visible recipients</source>
        <translation>没有可见的接收者</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="221"/>
        <source>Blind copies</source>
        <translation>密送</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailSendDialog.cpp" line="227"/>
        <source>%1, %n attachment(s)</source>
        <translation>
            <numerusform>%1，%n 个附件</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="229"/>
        <source>Contains</source>
        <translation>包含</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="233"/>
        <source>Protection</source>
        <translation>保护</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="235"/>
        <source>Encrypted</source>
        <translation>已加密</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="237"/>
        <source>Signed, not encrypted</source>
        <translation>已签名，未加密</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="239"/>
        <source>Not encrypted or signed</source>
        <translation>既未加密也未签名</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="264"/>
        <source>Send using</source>
        <translation>发送方式</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="299"/>
        <source>Result</source>
        <translation>结果</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="331"/>
        <source>Submission</source>
        <translation>提交</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="342"/>
        <source>Copy in Sent</source>
        <translation>在已发送中保存副本</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="519"/>
        <source>No password is stored for this account, so nothing can be sent through it. Set the password in Settings, under Mail Accounts.</source>
        <translation>此账户未存储密码，因此无法通过它发送任何内容。请在设置中的“邮件账户”下设置密码。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="528"/>
        <source>%1 port %2 · %3</source>
        <translation>%1 端口 %2 · %3</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="335"/>
        <location filename="../EMailSendDialog.cpp" line="344"/>
        <source>Stop</source>
        <translation>停止</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="357"/>
        <source>Details</source>
        <translation>详细信息</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="366"/>
        <source>Copy details</source>
        <translation>复制详细信息</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="414"/>
        <source>These addresses are given to the outgoing server only. They do not appear in the message, so no other recipient can see them.</source>
        <translation>这些地址仅提供给外发服务器。它们不会显示在邮件中，因此其他接收者无法看到。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="450"/>
        <source>Send</source>
        <translation>发送</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="452"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="501"/>
        <source>No outgoing account is configured.</source>
        <translation>未配置外发账户。</translation>
    </message>
    <message>
        <source>No password is stored for this account, so nothing can be sent through it. Set the password in Settings, under Mail Accounts, and turn on the option to remember it.</source>
        <translation type="vanished">此账户未存储密码，因此无法通过它发送任何内容。请在设置中的“邮件账户”下设置密码，并开启记住密码的选项。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="566"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="567"/>
        <source>Sending. This window will say what happened.</source>
        <translation>正在发送。此窗口将显示发送结果。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="668"/>
        <source>This account is set up for sending only, so there is no mailbox to keep a copy in.</source>
        <translation>此账户仅用于发送，因此没有可保存副本的邮箱。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="745"/>
        <source>a copy was put in %1, but it cannot be looked up afterwards: this message carries no Message-ID. A message sent exactly as it arrived is never given one, because adding it would change bytes a signature may cover.</source>
        <translation>副本已放入 %1，但之后无法查找：此消息没有 Message-ID。完全按原样发送的消息不会获得 Message-ID，因为添加它会改变可能被签名覆盖的字节。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="760"/>
        <source>no Sent folder could be identified for this account.</source>
        <translation>无法为此账户识别“已发送”文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="766"/>
        <source>the copy could not be written to the mailbox.</source>
        <translation>无法将副本写入邮箱。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="767"/>
        <source>the copy could not be written to the mailbox: %1</source>
        <translation>无法将副本写入邮箱：%1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="800"/>
        <source>Stopping...</source>
        <translation>正在停止...</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="811"/>
        <source>Still sending</source>
        <translation>仍在发送</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="812"/>
        <source>This message is still being sent.</source>
        <translation>此消息仍在发送中。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="814"/>
        <source>The server may already have accepted it. If you close this window now, you will not find out whether it was delivered, and sending it again could deliver it twice.</source>
        <translation>服务器可能已接受该消息。如果现在关闭此窗口，您将无法得知是否送达，而重新发送可能会导致重复投递。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="817"/>
        <source>Keep Waiting</source>
        <translation>继续等待</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="818"/>
        <source>Close Anyway</source>
        <translation>仍然关闭</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="869"/>
        <source>Not sent yet</source>
        <translation>尚未发送</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="872"/>
        <source>Sending...</source>
        <translation>正在发送...</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="876"/>
        <source>Unknown. The connection was lost after the message had been sent, so the server may or may not have accepted it. Check the Sent folder or the recipient before sending again: resending may deliver it twice.</source>
        <translation>未知。消息发送后连接已丢失，因此服务器可能已接受，也可能未接受。再次发送前请检查“已发送”文件夹或接收者：重新发送可能导致投递两次。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="882"/>
        <source>Yes, accepted by the outgoing mail server</source>
        <translation>是，外发邮件服务器已接受</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="896"/>
        <source>Not saved</source>
        <translation>未保存</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="901"/>
        <source>Saving a copy to Sent...</source>
        <translation>正在将副本保存到“已发送”...</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="920"/>
        <source>No copy was kept.</source>
        <translation>未保留副本。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="921"/>
        <source>The message was sent, but %1</source>
        <translation>消息已发送，但 %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="1001"/>
        <source>Sent at %1</source>
        <extracomment>%1 is the time of day it was sent, such as 10:42.</extracomment>
        <translation>发送于 %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="1003"/>
        <source>Sent at %1 · copy in %2</source>
        <extracomment>%1 is the time of day it was sent; %2 is the Sent folder.</extracomment>
        <translation>发送于 %1 · 副本位于 %2</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="677"/>
        <source>No password is stored for this account, so its mailbox could not be opened.</source>
        <translation>此账户未存储密码，因此无法打开其邮箱。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="787"/>
        <source>The mailbox could not be reached.</source>
        <translation>无法访问邮箱。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="788"/>
        <source>The mailbox could not be reached: %1</source>
        <translation>无法访问邮箱：%1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="897"/>
        <source>Waits until the message is sent</source>
        <translation>等待消息发送完成</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="909"/>
        <source>Yes, your mail server had already filed it in %1</source>
        <translation>是的，您的邮件服务器已将邮件归档到 %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="911"/>
        <source>Yes, saved to %1</source>
        <translation>是的，已保存到 %1</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="926"/>
        <source>Stopped: no copy was kept. The message was still sent.</source>
        <translation>已停止：未保留副本，但邮件仍已发送。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="964"/>
        <source>It is not known whether this was sent.</source>
        <translation>无法确认该邮件是否已发送。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="966"/>
        <source>Handed to the outgoing mail server.</source>
        <translation>已交给外发邮件服务器。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="968"/>
        <source>Not sent.</source>
        <translation>未发送。</translation>
    </message>
    <message>
        <source>Close (%1)</source>
        <translation type="vanished">关闭 (%1)</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="752"/>
        <source>a copy was put in %1, but the server failed before it could be looked up there. Check the folder before filing it again.</source>
        <translation>副本已放入 %1，但服务器在能够于该处查找它之前就发生故障。再次归档前请检查该文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="889"/>
        <source>Nothing to save: it was not sent</source>
        <translation>无可保存的内容：邮件未发送</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="208"/>
        <source>From:</source>
        <translation>发件人：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="214"/>
        <source>To:</source>
        <translation>收件人：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="221"/>
        <source>Blind copies:</source>
        <translation>密送：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="229"/>
        <source>Size:</source>
        <translation>大小：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="233"/>
        <source>Protection:</source>
        <translation>保护：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="245"/>
        <source>Send using:</source>
        <translation>发送方式：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="325"/>
        <source>Submission:</source>
        <translation>提交：</translation>
    </message>
    <message>
        <location filename="../EMailSendDialog.cpp" line="336"/>
        <source>Copy in Sent:</source>
        <translation>在“已发送”中保存副本：</translation>
    </message>
</context>
<context>
    <name>EMailStructureView</name>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Part</source>
        <translation>部件</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Size</source>
        <translation>大小</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Encoding</source>
        <translation>编码</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="81"/>
        <source>Covered by</source>
        <translation>由...覆盖</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="90"/>
        <location filename="../EMailStructureView.cpp" line="262"/>
        <source>No message is open.</source>
        <translation>没有打开的消息。</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="166"/>
        <source>Save Part...</source>
        <translation>保存部件...</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="175"/>
        <source>Import This Key</source>
        <translation>导入此密钥</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="179"/>
        <source>Copy Content-Type</source>
        <translation>复制 Content-Type</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="180"/>
        <source>Copy Name</source>
        <translation>复制名称</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="182"/>
        <source>Copy SHA-256</source>
        <translation>复制 SHA-256</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="215"/>
        <location filename="../EMailStructureView.cpp" line="223"/>
        <source>Save Part</source>
        <translation>保存部件</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="224"/>
        <source>Could not write %1.</source>
        <translation>无法写入 %1。</translation>
    </message>
    <message>
        <source>Cannot write %1.</source>
        <translation type="vanished">无法写入 %1。</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="251"/>
        <source>SHA-256 of this part: %1</source>
        <translation>此部分的 SHA-256：%1</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="273"/>
        <source>signature %1</source>
        <translation>签名 %1</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="308"/>
        <source>Where the signature sits in the message, not whether it is valid. The Security tab shows that.</source>
        <translation>签名在消息中的位置，而非其是否有效。后者由“安全”选项卡显示。</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="313"/>
        <source>not covered</source>
        <translation>未覆盖</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="320"/>
        <source>OpenPGP control part</source>
        <translation>OpenPGP 控制部分</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="323"/>
        <source>An OpenPGP key, which can be imported.</source>
        <translation>可导入的 OpenPGP 密钥。</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="327"/>
        <source>Content-ID: %1</source>
        <translation>Content-ID：%1</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="348"/>
        <source>This message has no parts to show.</source>
        <translation>此邮件没有可显示的部分。</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="352"/>
        <source>This message carries no signed section.</source>
        <translation>此邮件不包含已签名的部分。</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="360"/>
        <source>Signature %1 covers %2 (declared %3)</source>
        <translation>签名 %1 覆盖 %2（声明为 %3）</translation>
    </message>
    <message>
        <location filename="../EMailStructureView.cpp" line="364"/>
        <source>no algorithm</source>
        <translation>无算法</translation>
    </message>
</context>
<context>
    <name>EMailTransport</name>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1281"/>
        <source>That search text cannot be sent</source>
        <translation>该搜索文本无法发送</translation>
    </message>
    <message>
        <source>A search may only contain ordinary ASCII characters, with no line breaks. Try searching for a shorter part of the word.</source>
        <translation type="vanished">搜索只能包含普通 ASCII 字符，且不能包含换行符。请尝试搜索单词中较短的部分。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1283"/>
        <source>A search may not contain line breaks or control characters.</source>
        <translation>搜索不能包含换行符或控制字符。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1414"/>
        <location filename="../EMailImapWorker.cpp" line="1512"/>
        <source>That message is no longer in this folder</source>
        <translation>该邮件已不在此文件夹中</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1416"/>
        <source>It was moved or deleted after this list was loaded. Refresh the folder to see what is there now.</source>
        <translation>该邮件在列表加载后被移动或删除。请刷新文件夹以查看当前内容。</translation>
    </message>
    <message>
        <location filename="../EMailImapWorker.cpp" line="1432"/>
        <source>That message is too large to open</source>
        <translation>该邮件太大，无法打开。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="89"/>
        <source>The server&apos;s certificate is for a different host</source>
        <translation>服务器的证书适用于其他主机。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="91"/>
        <source>The certificate the server presented does not name the host you configured. This is what an interception looks like, so the connection was refused. Check the host name for a typo.</source>
        <translation>服务器提供的证书未包含您配置的主机名。这看起来像是中间人攻击，因此连接被拒绝。请检查主机名是否有拼写错误。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="102"/>
        <source>The server&apos;s certificate is not currently valid</source>
        <translation>服务器证书当前无效。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="104"/>
        <source>The certificate has expired or is not valid yet. If your computer&apos;s clock is wrong, fix that first; otherwise the server&apos;s certificate needs renewing. This cannot be bypassed by trusting the certificate.</source>
        <translation>该证书已过期或尚未生效。如果您的计算机时钟有误，请先修正；否则服务器证书需要续期。信任该证书也无法绕过此问题。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="116"/>
        <source>The server&apos;s certificate is not trusted</source>
        <translation>服务器证书不受信任。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="118"/>
        <source>The certificate was not issued by an authority your system trusts. That is expected for a self-hosted server with its own certificate. You can examine it and choose to trust this exact certificate for this account.</source>
        <translation>该证书并非由您系统信任的机构签发。对于自带证书的自托管服务器，这属于正常情况。您可以检查它，并选择为该账户信任这一确保证书。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="129"/>
        <source>The server&apos;s certificate could not be read</source>
        <translation>无法读取服务器证书。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="131"/>
        <source>The certificate is of a type this application cannot verify, so the connection was refused.</source>
        <translation>该证书的类型是本应用无法验证的，因此连接被拒绝。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="143"/>
        <source>The server&apos;s certificate has been distrusted</source>
        <translation>服务器证书已被设为不受信任</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="145"/>
        <source>Your system reports that this certificate was revoked or that it must not be trusted, so the connection was refused. This cannot be bypassed by trusting the certificate. Contact the mail provider.</source>
        <translation>您的系统报告该证书已被吊销或必须不被信任，因此连接被拒绝。信任该证书也无法绕过此问题。请联系邮件服务提供商。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="155"/>
        <source>The server&apos;s certificate was rejected</source>
        <translation>服务器的证书已被拒绝。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="157"/>
        <source>The certificate could not be verified, so the connection was refused.</source>
        <translation>无法验证该证书，因此连接被拒绝。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="185"/>
        <source>The server rejected the sender address</source>
        <translation>服务器拒绝了发件人地址。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="187"/>
        <source>The outgoing server would not accept mail from this address. It usually means the address does not match the account you signed in with.</source>
        <translation>发送服务器不接受来自此地址的邮件。这通常意味着该地址与您登录的账户不匹配。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="200"/>
        <source>The server rejected a recipient</source>
        <translation>服务器拒绝了一位接收者。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="202"/>
        <source>The server rejected the recipient %1</source>
        <translation>服务器拒绝了该接收者 %1。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="208"/>
        <source>The message was not sent to anyone. The server refused this recipient, and sending stops at the first refusal. Correct or remove the address and send again.</source>
        <translation>该邮件未发送给任何人。服务器拒绝了该接收者，发送在第一次拒绝时停止。请更正或删除该地址后重新发送。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="218"/>
        <source>The server rejected the message</source>
        <translation>服务器拒绝了该邮件。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="220"/>
        <source>The outgoing server accepted the sender and recipients but refused the message itself. Its reply is shown below and usually explains why, often because of a size limit or a content policy.</source>
        <translation>外发服务器接受了发件人和接收者，但拒绝了邮件本身。其回复显示在下方，通常会解释原因，常见原因是大小限制或内容策略。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="230"/>
        <source>The server refused to start an encrypted connection</source>
        <translation>服务器拒绝启动加密连接。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="233"/>
        <source>The connection was closed rather than continued unencrypted. Check whether this server expects a different security setting or port.</source>
        <translation>连接被关闭，而不是继续以非加密方式传输。请检查此服务器是否要求不同的安全设置或端口。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="243"/>
        <location filename="../EMailNetError.cpp" line="414"/>
        <source>Sign-in was refused</source>
        <translation>登录被拒绝。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="244"/>
        <source>The server did not accept the username and password.</source>
        <translation>服务器未接受用户名和密码。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="265"/>
        <source>The folder is no longer on the server; another mail program may have deleted or renamed it.</source>
        <translation>该文件夹已不在服务器上；另一个邮件程序可能已将其删除或重命名。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="271"/>
        <source>A folder with this name is already there.</source>
        <translation>已存在同名文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="275"/>
        <source>The server does not allow it.</source>
        <translation>服务器不允许此操作。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="279"/>
        <source>A limit of the server was reached.</source>
        <translation>已达到服务器限制。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="283"/>
        <source>The server is busy with it. Try again in a moment.</source>
        <translation>服务器正忙。请稍后重试。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="292"/>
        <source>The messages could not be moved</source>
        <translation>无法移动邮件</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="299"/>
        <source>The change could not be saved on the server</source>
        <translation>无法将更改保存到服务器</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="306"/>
        <source>The messages could not be deleted</source>
        <translation>无法删除邮件</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="315"/>
        <source>The folder could not be created</source>
        <translation>无法创建文件夹</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="318"/>
        <source>The folder could not be renamed</source>
        <translation>无法重命名文件夹</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="321"/>
        <source>The folder could not be deleted</source>
        <translation>无法删除文件夹</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="330"/>
        <location filename="../EMailNetError.cpp" line="440"/>
        <source>The folder could not be opened</source>
        <translation>无法打开文件夹。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="337"/>
        <source>The search could not be completed</source>
        <translation>无法完成搜索。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="344"/>
        <location filename="../EMailNetError.cpp" line="449"/>
        <source>The message could not be retrieved</source>
        <translation>无法获取该邮件。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="350"/>
        <source>The server rejected a command</source>
        <translation>服务器拒绝了命令。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="372"/>
        <source>The outcome is unknown</source>
        <translation>结果未知。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="383"/>
        <location filename="../EMailNetError.cpp" line="536"/>
        <source>Stopped</source>
        <translation>已停止。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="398"/>
        <source>The server stopped responding</source>
        <translation>服务器停止响应。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="415"/>
        <source>The server did not accept the username and password. If this account belongs to a provider that requires signing in through its own web page, an ordinary password will not work and you will need an app-specific password instead.</source>
        <translation>服务器未接受用户名和密码。如果此账户属于需要通过自己的网页登录的提供商，普通密码将无法使用，您需要使用应用专用密码。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="431"/>
        <source>The message is too large for this server</source>
        <translation>该邮件对此服务器来说过大。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="458"/>
        <source>The server sent an unexpected response</source>
        <translation>服务器发送了意外的响应。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="472"/>
        <source>The server could not be found</source>
        <translation>找不到服务器。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="474"/>
        <source>The host name did not resolve. Check it for a typo and check that this computer is online.</source>
        <translation>主机名无法解析。请检查是否有拼写错误，并确认此计算机已联网。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="482"/>
        <source>The server could not be reached</source>
        <translation>无法连接到服务器。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="484"/>
        <source>The host resolved but refused or ignored the connection. Check the port and security settings, and whether a firewall is in the way.</source>
        <translation>主机名已解析，但连接被拒绝或忽略。请检查端口和安全设置，以及是否存在防火墙拦截。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="494"/>
        <source>The encrypted connection could not be established</source>
        <translation>无法建立加密连接。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="496"/>
        <source>The server and this application could not agree on how to secure the connection. A server that only offers outdated encryption will fail here, which is deliberate.</source>
        <translation>服务器和此应用程序无法就如何确保连接安全达成一致。仅提供过旧加密的服务器将在此失败，这是有意为之。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="514"/>
        <source>The operation failed</source>
        <translation>操作失败</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="522"/>
        <source>%1 would not start an encrypted connection</source>
        <translation>%1 不会启动加密连接。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="525"/>
        <source>The connection was closed rather than continued unencrypted, so your password was never sent. Check whether this server expects a different security setting or a different port.</source>
        <translation>连接被关闭而不是继续未加密，因此您的密码从未被发送。请检查此服务器是否需要不同的安全设置或端口。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="543"/>
        <source>This folder changed on the server</source>
        <translation>此文件夹在服务器上已更改</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="545"/>
        <source>It was re-created after its list was read, so this message may now be another one. The list is read again.</source>
        <translation>该文件夹在读取其列表后被重新创建，因此这封邮件现在可能已是另一封。将重新读取列表。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="555"/>
        <source>The connection to the server was lost</source>
        <translation>与服务器的连接已断开</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="557"/>
        <source>Try again to connect once more. If it keeps happening, check that this computer is online and the server is running.</source>
        <translation>请再次尝试连接。如果问题持续出现，请检查此计算机是否在线以及服务器是否正在运行。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="570"/>
        <source>Something went wrong inside this application</source>
        <translation>此应用程序内部发生错误。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="343"/>
        <source>Sign-in was not attempted</source>
        <translation>未尝试登录</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="346"/>
        <source>The connection is not encrypted, so your password was never sent. Choose a Security setting that encrypts the connection.</source>
        <translation>连接未加密，因此从未发送您的密码。请选择会加密连接的安全设置。</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="359"/>
        <source>The server offers no way to sign in with a password</source>
        <translation>服务器不提供密码登录方式</translation>
    </message>
    <message>
        <location filename="../EMailNetError.cpp" line="362"/>
        <source>This application signs in with a password, and the server does not offer that here, so your password was never sent. Some providers only allow signing in through their own web page.</source>
        <translation>本应用使用密码登录，而服务器在此不提供该方式，因此从未发送您的密码。有些服务商只允许通过其网页登录。</translation>
    </message>
</context>
<context>
    <name>EMailWizard</name>
    <message>
        <location filename="../EMailWizardWidgets.cpp" line="111"/>
        <source>Step %1 of %2: %3</source>
        <translation>第 %1 步，共 %2 步：%3</translation>
    </message>
    <message>
        <location filename="../EMailWizardWidgets.cpp" line="312"/>
        <source>Back</source>
        <translation>上一步</translation>
    </message>
    <message>
        <location filename="../EMailWizardWidgets.cpp" line="313"/>
        <source>Continue</source>
        <translation>继续</translation>
    </message>
</context>
<context>
    <name>ModuleEMail</name>
    <message>
        <location filename="../EMailModule.cpp" line="383"/>
        <source>E-Mail</source>
        <translation>电子邮件</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="384"/>
        <source>E-Mail Message (*.eml);;All Files (*)</source>
        <translation>电子邮件 (*.eml);;所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="389"/>
        <source>Mail Accounts</source>
        <translation>邮件账户</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="390"/>
        <source>mail,email,imap,smtp,account,send</source>
        <translation>mail,email,imap,smtp,account,send,邮件,电子邮件,账户,发送</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="395"/>
        <location filename="../EMailModule.cpp" line="1649"/>
        <source>Mailbox</source>
        <translation>邮箱</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="395"/>
        <source>mail,email,inbox,imap,read</source>
        <translation>mail,email,inbox,imap,read,邮件,电子邮件,收件箱,读取</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1650"/>
        <source>Read the mail of your accounts in a tab.</source>
        <translation>在标签页中阅读账户的邮件。</translation>
    </message>
    <message>
        <source>IMAP Controller</source>
        <translation type="vanished">IMAP 控制器</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1628"/>
        <source>Mail Editor</source>
        <translation>邮件编辑器</translation>
    </message>
    <message>
        <location filename="../EMailModule.cpp" line="1629"/>
        <source>Open a new text editor for email.</source>
        <translation>打开新的电子邮件文本编辑器。</translation>
    </message>
    <message>
        <source>Open IMAP Controller</source>
        <translation type="vanished">打开 IMAP 控制器</translation>
    </message>
    <message>
        <source>Open IMAP Controller Dialog</source>
        <translation type="vanished">打开 IMAP 控制器对话框</translation>
    </message>
    <message>
        <source>No mail account</source>
        <translation type="vanished">没有邮件账户</translation>
    </message>
    <message>
        <source>Configure a mail account with IMAP enabled in Settings first.</source>
        <translation type="vanished">请先在设置中配置启用 IMAP 的邮件账户。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2471"/>
        <source>Signed part no longer in canonical form</source>
        <translation>签名部分不再符合规范形式</translation>
    </message>
    <message>
        <source>The signed part contains line endings that are not CRLF, which is not the form a signature is computed over. Something rewrote this message after it was signed, normally a program that changed line endings while saving or copying it rather than an attack. The signature cannot verify against these bytes, and importing the sender&apos;s key will not change that. Checking it needs the original, unmodified message.</source>
        <translation type="vanished">签名部分包含的行结尾不是 CRLF，这不是计算签名时所依据的形式。此消息在签名后被某些程序重写，通常是某个程序在保存或复制时更改了行结尾，而非攻击。签名无法针对这些字节验证，导入发送者的密钥也不会改变这一点。要检查它，需要原始未修改的消息。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2493"/>
        <source>Duplicate %1 header</source>
        <translation>重复的 %1 标头</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2494"/>
        <source>This message carries %1 copies of a header that may appear only once. Different mail programs pick different copies, so what you see here may not be what another reader sees.</source>
        <translation>此消息携带了 %1 份只能出现一次的标头。不同的邮件程序会选择不同的副本，因此您在这里看到的内容可能与其他读者看到的不同。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2507"/>
        <source>Address may be disguised</source>
        <translation>地址可能被伪装</translation>
    </message>
    <message>
        <source>The domain in &quot;%1&quot; uses characters that can be drawn to look like a different, familiar address.</source>
        <translation type="vanished">&quot;%1&quot; 中的域名使用了可被绘制成看似另一个熟悉地址的字符。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2522"/>
        <source>Replies go somewhere else</source>
        <translation>回复发往别处</translation>
    </message>
    <message>
        <source>This message is from &quot;%1&quot; but replies would be sent to &quot;%2&quot;, which is a different domain.</source>
        <translation type="vanished">此消息来自 &quot;%1&quot;，但回复将发送到 &quot;%2&quot;，这是不同的域名。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2343"/>
        <source>On %1, %2 wrote:</source>
        <translation>在 %1，%2 写道：</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2345"/>
        <source>%1 wrote:</source>
        <translation>%1 写道：</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2472"/>
        <source>The signed part contains line endings that are not CRLF, which is not the form the signature was computed over. Something rewrote this message after it was signed, usually a program that changed line endings while saving or copying it, not an attack. The signature cannot verify against these bytes, and importing the sender&apos;s key will not change that. Checking it needs the original, unmodified message.</source>
        <translation>签名部分包含的行结尾不是 CRLF，这不是签名计算所采用的形式。消息在签名后被重写，通常是某个程序在保存或复制时改变了行结尾，并非攻击。签名无法根据这些字节验证，导入发件人的密钥也不会改变这一点。要验证它，需要原始未修改的消息。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2508"/>
        <source>The domain in &quot;%1&quot; uses characters that can be made to look like a different, familiar address.</source>
        <translation>“%1”中的域名使用了可被绘制成另一个熟悉地址的字符。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2523"/>
        <source>This message is from &quot;%1&quot;, but replies would be sent to &quot;%2&quot;, which is a different domain.</source>
        <translation>此消息来自 “%1”，但回复将发送到 “%2”，这是不同的域名。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2537"/>
        <source>Malformed signed section</source>
        <translation>签名部分格式错误</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2538"/>
        <source>A signed section must contain exactly two parts; this one contains %1. It may not verify, and what it covers is ambiguous.</source>
        <translation>签名部分必须恰好包含两个部分；此部分包含 %1 个。它可能无法验证，且其覆盖范围不明确。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2546"/>
        <source>Malformed encrypted section</source>
        <translation>加密部分格式错误</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2547"/>
        <source>An encrypted section must contain exactly two parts; this one contains %1.</source>
        <translation>加密部分必须恰好包含两个部分；此部分包含 %1 个。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2559"/>
        <source>Not everything is signed</source>
        <translation>并非所有内容都已签名</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2560"/>
        <source>%n part(s) of this message sit outside the signature. They arrived unauthenticated and could have been added or changed by anyone in the path.</source>
        <translation>
            <numerusform>此消息的 %n 个部分位于签名之外。它们未经认证到达，路径上的任何人都可能添加或更改。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2607"/>
        <source>This message carries %n OpenPGP public key(s). A key arriving in a message proves nothing about who sent it: anyone can attach any key, including one they made for the name on the From line.</source>
        <translation>
            <numerusform>此消息带有 %n 个 OpenPGP 公钥。消息中附带的密钥不能证明其发送者身份：任何人都可以附加任何密钥，包括他们为发件人行上的名称所创建的密钥。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2617"/>
        <source>This message carries %n signature file(s) that are not part of its own signed structure. Opening the message does not check them; they sign something else.</source>
        <translation>
            <numerusform>此消息带有 %n 个签名文件，这些文件不属于其自身签名结构的一部分。打开消息不会检查这些文件；它们为其他内容签名。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2629"/>
        <source>This message carries a Bcc header naming %n recipient(s). Anyone who received it can see who was blind-copied.</source>
        <translation>
            <numerusform>此消息带有 Bcc 标头，列出了 %n 个接收者。任何收到此消息的人都可以看到谁被密送。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2664"/>
        <source>%n part(s) of this message would go out without the signature covering them.</source>
        <translation>
            <numerusform>此消息的 %n 个部分将在没有签名覆盖的情况下发出。</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2691"/>
        <source>Not encrypted</source>
        <translation>未加密</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2692"/>
        <source>The message this answers or forwards was encrypted, but this one is not. Encrypt it first (Operations menu).</source>
        <translation>此消息所回复或转发的原始消息已加密，但此消息未加密。请先加密此消息（操作菜单）。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2701"/>
        <source>Blind recipients may be identifiable</source>
        <translation>密件抄送接收者可能被识别</translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2702"/>
        <source>This message is encrypted and has %n blind recipient(s). An encrypted message lists the key ID of every key it was encrypted to, and every recipient can read that list. If a blind recipient&apos;s key was used, everyone who receives the message can tell they got it.</source>
        <translation>
            <numerusform>此消息已加密，并且有 %n 个密件抄送接收者。加密消息会列出其加密所用每个密钥的密钥 ID，而每个接收者都能读取该列表。如果使用了某个密件抄送接收者的密钥，那么每个收到此消息的人都能知道该接收者收到了此消息。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <location filename="../EMailHelper.cpp" line="2711"/>
        <source>%n blind recipient(s) will receive this message without appearing anywhere in it.</source>
        <translation>
            <numerusform>%n 个密件抄送接收者将收到此消息，但不会在消息中的任何位置出现。</numerusform>
        </translation>
    </message>
    <message>
        <source>%1 part(s) of this message sit outside the signature. They arrived unauthenticated and could have been added or changed by anyone in the path.</source>
        <translation type="vanished">此消息的 %1 个部分位于签名之外。它们未经认证到达，路径上的任何人都可能添加或更改。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2574"/>
        <source>Signature covers the encrypted data only</source>
        <translation>签名仅覆盖加密数据</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2575"/>
        <source>This signature was made over the encrypted block, not over the message inside it. It shows who sent the ciphertext along; it does not say who wrote what you are reading, and anyone could have signed a copy of this same block.</source>
        <translation>此签名是针对加密块生成的，而非针对其内部的消息。它表明谁发送了密文，但不能说明谁编写了你正在阅读的内容；任何人都可能对同一加密块的副本进行签名。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2606"/>
        <source>Public key attached</source>
        <translation>附带公钥</translation>
    </message>
    <message>
        <source>This message carries %1 OpenPGP public key(s). A key arriving in a message proves nothing about who sent it: anyone can attach any key, including one they made for the name on the From line.</source>
        <translation type="vanished">此消息带有 %1 个 OpenPGP 公钥。消息中附带的密钥不能证明其发送者身份：任何人都可以附加任何密钥，包括他们为发件人行上的名称所创建的密钥。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2616"/>
        <source>Detached signature attached</source>
        <translation>附带分离式签名</translation>
    </message>
    <message>
        <source>This message carries %1 signature file(s) that are not part of its own signed structure. Opening the message does not check them; they sign something else.</source>
        <translation type="vanished">此消息带有 %1 个签名文件，这些文件不属于其自身签名结构的一部分。打开消息不会检查这些文件；它们为其他内容签名。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2628"/>
        <source>Blind recipients are visible</source>
        <translation>密件抄送接收者可见</translation>
    </message>
    <message>
        <source>This message carries a Bcc header naming %1 recipient(s). Anyone who received it can see who was blind-copied.</source>
        <translation type="vanished">此消息带有 Bcc 标头，列出了 %1 个接收者。任何收到此消息的人都可以看到谁被密送。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2646"/>
        <source>Nothing is signed</source>
        <translation>未签名任何内容</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2647"/>
        <source>This message carries no signature, so the recipient cannot tell that it came from you or that it arrived unchanged.</source>
        <translation>此消息没有签名，因此接收者无法判断它是否来自您，也无法判断其是否未被更改。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2663"/>
        <source>Some parts are not signed</source>
        <translation>部分内容未签名</translation>
    </message>
    <message>
        <source>%1 part(s) of this message would go out without the signature covering them.</source>
        <translation type="vanished">此消息的 %1 个部分将在没有签名覆盖的情况下发出。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2710"/>
        <source>Blind recipients</source>
        <translation>隐藏接收者</translation>
    </message>
    <message>
        <source>%1 blind recipient(s) will be included in encryption but will not appear anywhere in the message.</source>
        <translation type="vanished">%1 个隐藏接收者将包含在加密中，但不会出现在消息的任何位置。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2719"/>
        <source>Bcc header present</source>
        <translation>存在 Bcc 标头</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2720"/>
        <source>This message carries a Bcc header. Sending it would tell every recipient who was blind-copied.</source>
        <translation>此消息带有 Bcc 标头。发送它会告诉每个接收者谁被密送。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2728"/>
        <source>Recipient may be disguised</source>
        <translation>接收者可能被伪装</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2729"/>
        <source>The domain in &quot;%1&quot; uses characters that can be made to look like a different address. Check it before sending.</source>
        <translation>“%1”中的域名使用了可被绘制成另一个地址的字符。发送前请检查。</translation>
    </message>
    <message>
        <source>The domain in &quot;%1&quot; uses characters that can be drawn to look like a different address. Check it before sending.</source>
        <translation type="vanished">“%1”中的域名使用了可被伪装成其他地址的字符。发送前请检查。</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2736"/>
        <source>No recipients</source>
        <translation>无接收者</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="2737"/>
        <source>This message is not addressed to anyone.</source>
        <translation>此消息未指定任何接收者。</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="362"/>
        <source>Issued by: %1</source>
        <translation>签发者：%1</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="363"/>
        <source>Valid for: %1</source>
        <translation>适用于：%1</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="364"/>
        <source>NOT valid for %1: it names a different host</source>
        <translation>不适用于 %1：它指定了不同的主机</translation>
    </message>
    <message>
        <location filename="../EMailTlsSetup.cpp" line="367"/>
        <source>Valid from %1 to %2</source>
        <translation>有效期从 %1 到 %2</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1260"/>
        <source>Not checked</source>
        <translation>未检查</translation>
    </message>
    <message>
        <location filename="../EMailHelper.cpp" line="1261"/>
        <source>This message could not be read back to check it before sending: it is larger or has more parts than this program reads. Whether it is encrypted, and whether it reveals blind recipients, was not checked.</source>
        <translation>此消息无法在发送前回读检查：它的大小或组成部分数量超出了本程序可读取的范围。是否已加密以及是否会暴露密送接收者均未检查。</translation>
    </message>
</context>
</TS>
