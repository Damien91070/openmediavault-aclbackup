<?php
class OMVRpcServiceAclBackupDownload extends \OMV\Rpc\ServiceAbstract
{
    public function getName() { return "AclBackupDownload"; }
    public function initialize() { $this->registerMethod("getFile"); }
    public function getFile($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        $result = \OMV\Rpc\Rpc::call("AclBackup", "downloadBackup", $params, $context,
            \OMV\Rpc\Rpc::MODE_REMOTE, true);
        $content = base64_decode($result["content"], true);
        if ($content === false) {
            throw new \OMV\Exception("Invalid backup download");
        }
        return ["filename" => $result["file"], "content" => $content,
            "headers" => ["Content-Type" => "application/octet-stream"]];
    }
}
