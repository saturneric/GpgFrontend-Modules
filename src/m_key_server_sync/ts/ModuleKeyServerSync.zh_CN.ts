<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN">
<context>
    <name>KeyServerSettingsPage</name>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="17"/>
        <location filename="../KeyServerSettingsPage.cpp" line="57"/>
        <source>Key Server List</source>
        <translation>密钥服务器列表</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="49"/>
        <location filename="../KeyServerSettingsPage.cpp" line="58"/>
        <source>Add a Key Server</source>
        <translation>添加密钥服务器</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="82"/>
        <location filename="../KeyServerSettingsPage.cpp" line="59"/>
        <source>Operations</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="60"/>
        <location filename="../KeyServerSettingsPage.cpp" line="61"/>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="88"/>
        <location filename="../KeyServerSettingsPage.cpp" line="62"/>
        <source>Set As Default</source>
        <translation>设为默认</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="95"/>
        <location filename="../KeyServerSettingsPage.cpp" line="63"/>
        <source>Test Selected</source>
        <translation>测试所选</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.ui" line="102"/>
        <location filename="../KeyServerSettingsPage.cpp" line="64"/>
        <source>Delete Selected</source>
        <translation>删除所选</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="66"/>
        <source>https://keys.example.org</source>
        <translation>https://keys.example.org</translation>
    </message>
    <message>
        <source>A new key server is tested against the HKP and VKS interfaces before it is added. Searching uses HKP; publishing and refreshing use VKS.</source>
        <translation type="vanished">新密钥服务器在添加前会通过 HKP 和 VKS 接口进行测试。搜索使用 HKP；发布和刷新使用 VKS。</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="67"/>
        <source>A new key server is tested against the HKP and VKS interfaces before it is added. Searching uses HKP. Publishing and refreshing always use the default server: over VKS where it offers it, over HKP otherwise.</source>
        <translation>新密钥服务器在添加前会通过 HKP 和 VKS 接口进行测试。搜索使用 HKP。发布和刷新始终使用默认服务器：如果默认服务器支持 VKS 则通过 VKS，否则通过 HKP。</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="74"/>
        <source>Address</source>
        <translation>地址</translation>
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
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="75"/>
        <source>Last Tested</source>
        <translation>上次测试</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="108"/>
        <source>yes</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="109"/>
        <source>no</source>
        <translation>否</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="127"/>
        <source>Verified</source>
        <translation>已验证</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="127"/>
        <source>Unverified</source>
        <translation>未验证</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="136"/>
        <source>never</source>
        <translation>从未</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="162"/>
        <source>Invalid Address</source>
        <translation>无效地址</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="163"/>
        <source>&quot;%1&quot; is not a valid key server address.</source>
        <translation>&quot;%1&quot; 不是有效的密钥服务器地址。</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="173"/>
        <source>Already Listed</source>
        <translation>已列出</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="174"/>
        <source>%1 is already in the key server list.</source>
        <translation>%1 已在密钥服务器列表中。</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="180"/>
        <source>Insecure Key Server Address</source>
        <translation>不安全的密钥服务器地址</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="181"/>
        <source>%1 uses plain HTTP, so anyone on the network can see and change what you look up or publish. Add it anyway?</source>
        <translation>%1 使用明文 HTTP，网络上的任何人都可以查看或篡改您查询或发布的内容。仍然添加吗？</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="229"/>
        <source>No Verified Publishing</source>
        <translation>无验证发布</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="230"/>
        <source>%1 does not support the VKS interface, so publishing and refreshing will use HKP instead.

Over HKP the server does not confirm your email address, and an uploaded key cannot be removed again.

Use %1 as the default anyway?</source>
        <translation>%1 不支持 VKS 接口，因此发布和刷新将改用 HKP。

通过 HKP，服务器不会确认您的电子邮件地址，且上传的密钥无法再次删除。

仍然将 %1 设为默认服务器吗？</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="291"/>
        <source>Key Server Not Verified</source>
        <translation>密钥服务器未验证</translation>
    </message>
    <message>
        <location filename="../KeyServerSettingsPage.cpp" line="292"/>
        <source>%1 did not answer as a key server.

%2

It has been added and marked unverified; use Test Selected to try again.</source>
        <translation>%1 未以密钥服务器身份响应。

%2

该服务器已添加并标记为未验证；请使用“测试所选”重试。</translation>
    </message>
</context>
<context>
    <name>ModuleKeyServerSync</name>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="459"/>
        <source>The following email addresses have status:
</source>
        <translation>以下电子邮件地址的状态为：
</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="466"/>
        <source>Could not parse status information.</source>
        <translation>无法解析状态信息。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="439"/>
        <location filename="../KeyServerSyncModule.cpp" line="477"/>
        <source>Public Key Upload Successful</source>
        <translation>公钥上传成功</translation>
    </message>
    <message>
        <source>The public key was successfully uploaded to the key server keys.openpgp.org.
Fingerprint: %1

%2
Please check your email (%3) for further verification from keys.openpgp.org.

Note: For verification, you can find more information here: https://keys.openpgp.org/about</source>
        <translation type="vanished">公钥已成功上传至密钥服务器 keys.openpgp.org。
指纹：%1

%2
请检查您的电子邮件（%3）以获取 keys.openpgp.org 的进一步验证信息。

注意：如需了解验证详情，请访问：https://keys.openpgp.org/about</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="408"/>
        <location filename="../KeyServerSyncModule.cpp" line="430"/>
        <location filename="../KeyServerSyncModule.cpp" line="492"/>
        <source>Key Upload Failed</source>
        <translation>密钥上传失败</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="409"/>
        <source>Failed to export the public key before uploading.
Key: %1</source>
        <translation>上传前导出公钥失败。
密钥：%1</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="478"/>
        <source>The public key was successfully uploaded to the key server %3.
Fingerprint: %1

%2
%3 shows the email addresses in a key only after each one has been confirmed. GpgFrontend does not ask the server to send the confirmation email: request it on the website of %3.</source>
        <translation>公钥已成功上传至密钥服务器 %3。
指纹：%1

%2
%3 仅在密钥中的每个电子邮件地址都经过确认后才会显示这些地址。GpgFrontend 不会请求服务器发送确认邮件：请在 %3 的网站上申请发送。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="431"/>
        <location filename="../KeyServerSyncModule.cpp" line="493"/>
        <source>Failed to upload public key to the server.
Fingerprint: %1
Error: %2</source>
        <translation>无法将公钥上传至服务器。
指纹：%1
错误：%2</translation>
    </message>
    <message>
        <source>The key server did not return a key.</source>
        <translation type="vanished">密钥服务器未返回任何密钥。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="161"/>
        <source>Publish Without Verification?</source>
        <translation>无验证发布？</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="162"/>
        <source>%1 does not support verified publishing (VKS), so the key would be uploaded over HKP instead.

The server will not confirm your email address, and the upload cannot be undone: HKP key servers do not allow keys to be removed.

Publish to %1 anyway?</source>
        <translation>%1 不支持已验证发布（VKS），因此密钥将通过 HKP 上传。

服务器不会确认您的电子邮件地址，且上传无法撤销 — HKP 密钥服务器不允许删除密钥。

仍然发布到 %1？</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="242"/>
        <source>%1: the public key could not be exported</source>
        <translation>%1：无法导出公钥</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="283"/>
        <source>Key Refresh Stopped</source>
        <translation>密钥刷新已停止</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="284"/>
        <source>Key Publishing Stopped</source>
        <translation>密钥发布已停止</translation>
    </message>
    <message>
        <source>the key server also sent %1 key(s) that were not asked for; they were not imported</source>
        <translation type="vanished">密钥服务器还发送了 %1 个未请求的密钥；这些密钥未被导入</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="312"/>
        <source>the fetched keys could not be imported: the key database is no longer available</source>
        <translation>无法导入已获取的密钥：密钥数据库已不可用</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="320"/>
        <source>Key Refresh Finished</source>
        <translation>密钥刷新完成</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="324"/>
        <source>Key Publishing Finished</source>
        <translation>密钥发布完成</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="347"/>
        <source>A key server operation is already running. Try again when it has finished.</source>
        <translation>已有密钥服务器操作正在运行，请待其完成后重试。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="392"/>
        <source>Key Servers</source>
        <translation>密钥服务器</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="393"/>
        <source>keyserver,key server,hkp,vks,publish,search</source>
        <translation>keyserver,key server,hkp,vks,publish,search,密钥服务器,发布,搜索</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="440"/>
        <source>The public key was uploaded to the key server %2 over HKP.
Fingerprint: %1</source>
        <translation>公钥已通过 HKP 上传至密钥服务器 %2。
指纹：%1</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="520"/>
        <location filename="../KeyServerSyncModule.cpp" line="527"/>
        <location filename="../KeyServerSyncModule.cpp" line="538"/>
        <source>Key Update Failed</source>
        <translation>密钥更新失败</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="521"/>
        <source>%1 did not return the requested key, so nothing was imported.
Key ID: %2</source>
        <translation>%1 未返回所请求的密钥，因此未导入任何密钥。
密钥 ID：%2</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="528"/>
        <source>The public key was fetched but could not be imported, because its key database is no longer available.
Key ID: %1</source>
        <translation>已获取公钥，但无法导入，因为其密钥数据库已不可用。
密钥 ID：%1</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="539"/>
        <source>Failed to retrieve public key from %3.
Key ID: %1
Error: %2</source>
        <translation>无法从 %3 获取公钥。
密钥 ID：%1
错误：%2</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="582"/>
        <source>Upload the public key to the key server used for syncing</source>
        <translation>将公钥上传到用于同步的密钥服务器</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="594"/>
        <source>Import the latest copy of the public key from the key server</source>
        <translation>从密钥服务器导入该公钥的最新副本</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="606"/>
        <source>Check Publication Status</source>
        <translation>检查发布状态</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="607"/>
        <source>Ask the key server whether it has this public key</source>
        <translation>询问密钥服务器是否存有此公钥</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="676"/>
        <source>Publication Status</source>
        <translation>发布状态</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="681"/>
        <source>The public key has been published on %1.</source>
        <translation>公钥已在 %1 上发布。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="686"/>
        <source>The public key is not published on %1.</source>
        <translation>公钥未在 %1 上发布。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="690"/>
        <source>Could not ask %1 about this key.

%2</source>
        <translation>无法向 %1 查询此密钥。

%2</translation>
    </message>
    <message>
        <source>Failed to retrieve public key from the server.
Key ID: %1
Error: %2</source>
        <translation type="vanished">无法从服务器获取公钥。
密钥 ID：%1
错误：%2</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="346"/>
        <location filename="../KeyServerSyncModule.cpp" line="377"/>
        <location filename="../KeyServerSyncModule.cpp" line="618"/>
        <source>Key Server</source>
        <translation>密钥服务器</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="619"/>
        <source>Import public keys from a trusted key server.</source>
        <translation>从受信任的密钥服务器导入公钥。</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="583"/>
        <location filename="../KeyServerSyncModule.cpp" line="596"/>
        <location filename="../KeyServerSyncModule.cpp" line="608"/>
        <source>Key Server Operations</source>
        <translation>密钥服务器操作</translation>
    </message>
    <message numerus="yes">
        <location filename="../KeyServerSyncModule.cpp" line="309"/>
        <source>the key server also sent %n key(s) that were not asked for; they were not imported</source>
        <translation>
            <numerusform>密钥服务器还发送了 %n 个未请求的密钥；这些密钥未被导入</numerusform>
        </translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="581"/>
        <source>Publish Public Key to Key Server</source>
        <translation>将公钥发布到密钥服务器</translation>
    </message>
    <message>
        <location filename="../KeyServerSyncModule.cpp" line="593"/>
        <source>Refresh Public Key From Key Server</source>
        <translation>从密钥服务器更新公钥</translation>
    </message>
    <message>
        <location filename="../KeyServerProbe.cpp" line="246"/>
        <source>The server could not be reached.</source>
        <translation>无法连接到服务器。</translation>
    </message>
    <message>
        <location filename="../KeyServerProbe.cpp" line="247"/>
        <source>The server responded, but not as a key server: it supports neither the HKP nor the VKS interface.</source>
        <translation>服务器已响应，但并非密钥服务器：它既不支持 HKP 协议，也不支持 VKS 接口。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="46"/>
        <source>Failed:</source>
        <translation>失败：</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="81"/>
        <source>The key server does not have this key.</source>
        <translation>密钥服务器没有此密钥。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="90"/>
        <source>%1 of %2 keys were fetched from the key server.</source>
        <translation>已从密钥服务器获取 %2 个密钥中的 %1 个。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="99"/>
        <source>%1 of %2 keys were published to the key server %3.</source>
        <translation>已将 %2 个密钥中的 %1 个发布到密钥服务器 %3。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="108"/>
        <source>The key databases were changed while this was running, so it was stopped after %1 of %2 keys. Nothing fetched was imported. Please start it again.</source>
        <translation>运行期间密钥数据库发生了更改，因此在处理 %2 个密钥中的 %1 个后停止。已获取的内容均未导入。请重新启动。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="126"/>
        <source>The key server&apos;s reply was not a key.</source>
        <translation>密钥服务器的回复不是密钥。</translation>
    </message>
    <message>
        <location filename="../VKSInterface.cpp" line="144"/>
        <source>The key server sent a reply that could not be read.</source>
        <translation>密钥服务器发送了无法读取的回复。</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="66"/>
        <source>Unknown (%1)</source>
        <translation>未知（%1）</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="92"/>
        <source>%1 bits</source>
        <translation>%1 位</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="98"/>
        <source>Revoked</source>
        <translation>已吊销</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="99"/>
        <source>Disabled</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="100"/>
        <source>Expired</source>
        <translation>已过期</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="102"/>
        <source>Valid</source>
        <translation>有效</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="103"/>
        <source>, </source>
        <translation>，</translation>
    </message>
    <message>
        <location filename="../PKSInterface.cpp" line="224"/>
        <location filename="../PKSInterface.cpp" line="266"/>
        <location filename="../VKSInterface.cpp" line="124"/>
        <source>The key server&apos;s reply was too large.</source>
        <translation>密钥服务器的回复过大。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="110"/>
        <source>%1 has this public key. It shows the email addresses in a key only after each one has been confirmed, so whether the key can be found by its addresses is not known here.</source>
        <translation>%1 拥有此公钥。它只在每个电子邮件地址都确认后才显示密钥中的地址，因此此处无法得知能否通过地址找到该密钥。</translation>
    </message>
    <message>
        <location filename="../KeyServerBatchLogic.cpp" line="113"/>
        <source>%1 has this public key, but none of its email addresses has been confirmed there, so the key cannot be found by an address.</source>
        <translation>%1 有此公钥，但其电子邮件地址均未在该处确认，因此无法通过地址找到此密钥。</translation>
    </message>
    <message numerus="yes">
        <location filename="../KeyServerBatchLogic.cpp" line="121"/>
        <source>%1 has this public key with %n confirmed email address(es), by which the key can be found.</source>
        <translation>
            <numerusform>%1 有此公钥，其中 %n 个电子邮件地址已确认，可通过这些地址找到此密钥。</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>SearchKeyDialog</name>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="110"/>
        <source>Key ID</source>
        <translation>密钥 ID</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="110"/>
        <source>UID</source>
        <translation>UID</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="110"/>
        <source>Creation Date</source>
        <translation>创建日期</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="111"/>
        <source>Expiration Date</source>
        <translation>到期日期</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="111"/>
        <source>Algorithm</source>
        <translation>算法</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="111"/>
        <source>Key Size</source>
        <translation>密钥大小</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="112"/>
        <source>Status</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="115"/>
        <source>By Key ID</source>
        <translation>按密钥 ID</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="116"/>
        <source>By Email</source>
        <translation>按电子邮件</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="117"/>
        <source>By Fingerprint</source>
        <translation>按指纹</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="120"/>
        <source>Enter a value, then press Enter or Search</source>
        <translation>输入值，然后按回车或搜索</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="163"/>
        <source>Search value is empty.</source>
        <translation>搜索值不能为空。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="179"/>
        <source>Key server URL is empty.</source>
        <translation>密钥服务器 URL 不能为空。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="188"/>
        <source>Invalid key server URL format.</source>
        <translation>密钥服务器 URL 格式无效。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="201"/>
        <source>Invalid email format.</source>
        <translation>电子邮件格式无效。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="216"/>
        <source>Invalid fingerprint format. It should be a hex string of length 16, 40 or 64.</source>
        <translation>指纹格式无效。应为长度为 16、40 或 64 的十六进制字符串。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="384"/>
        <source>The key server did not return the key that was picked, or it can only be named by a short key ID. Nothing was imported.</source>
        <translation>密钥服务器未返回所选密钥，或该密钥只能通过短密钥 ID 标识。未导入任何密钥。</translation>
    </message>
    <message>
        <source>Invalid fingerprint format. It should be a hex string of length 16 or 40.</source>
        <translation type="vanished">指纹格式无效。应为长度为 16 或 40 的十六进制字符串。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="230"/>
        <source>Invalid Key ID format. It should be a hex string of length 8 or 16.</source>
        <translation>密钥 ID 格式无效。应为长度为 8 或 16 的十六进制字符串。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="236"/>
        <source>Unknown search type.</source>
        <translation>未知的搜索类型。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="273"/>
        <location filename="../SearchKeyDialog.cpp" line="283"/>
        <source>No keys found matching your search.</source>
        <translation>未找到与搜索匹配的密钥。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="302"/>
        <source>(no user ID published)</source>
        <translation>(未发布用户 ID)</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="306"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="310"/>
        <source>Never</source>
        <translation>永不</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.cpp" line="375"/>
        <source>No GPG context is available.</source>
        <translation>没有可用的 GPG 上下文。</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="14"/>
        <source>Search Keys</source>
        <translation>搜索密钥</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="36"/>
        <source>Key Server</source>
        <translation>密钥服务器</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="56"/>
        <source>Search Type</source>
        <translation>搜索类型</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="66"/>
        <source>Search Value</source>
        <translation>搜索值</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="85"/>
        <source>Search</source>
        <translation>搜索</translation>
    </message>
    <message>
        <location filename="../SearchKeyDialog.ui" line="105"/>
        <source>Tips: double click to import the selected key.</source>
        <translation>提示：双击可导入所选密钥。</translation>
    </message>
    <message>
        <location filename="../../../../../SearchKeyDialog.cpp" line="234"/>
        <source>Insecure Key Server Address</source>
        <translation>不安全的密钥服务器地址</translation>
    </message>
    <message>
        <location filename="../../../../../SearchKeyDialog.cpp" line="235"/>
        <source>%1 uses plain HTTP, so anyone on the network can see and change what you look up. Search anyway?</source>
        <translation>%1 使用未加密的 HTTP，网络上的任何人都能看到并更改你查找的内容。仍要搜索吗？</translation>
    </message>
</context>
</TS>
