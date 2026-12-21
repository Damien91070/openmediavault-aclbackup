<?php
/**
 * ACL Backup RPC service — alpha: export only.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
namespace Engined\Rpc;

class AclBackup extends \OMV\Rpc\ServiceAbstract
{
    public function getName()
    {
        return "AclBackup";
    }

    public function initialize()
    {
        $this->registerMethod("getShareList");
        $this->registerMethod("exportShare");
    }

    public function getShareList($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        $this->validateMethodParams($params, "rpc.common.getlist");
        $result = $this->runCli(["list"]);
        $rows = json_decode_safe($result, true);
        if (!is_array($rows)) {
            throw new \OMV\Exception("Unexpected ACL backup share list response");
        }
        return $this->applyFilter(
            $rows,
            $params["start"],
            $params["limit"],
            $params["sortfield"],
            $params["sortdir"]
        );
    }

    public function exportShare($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        if (!is_array($params) || !isset($params["uuid"]) ||
            !is_string($params["uuid"]) ||
            !preg_match('/^[0-9a-fA-F-]{36}$/D', $params["uuid"])) {
            throw new \OMV\Exception("Invalid shared folder UUID");
        }
        $output = $this->runCli([
            "export", "--uuid", $params["uuid"],
            "--output-dir", "/var/lib/openmediavault/aclbackup"
        ]);
        $decoded = json_decode_safe($output, true);
        if (!is_array($decoded) || !isset($decoded["file"])) {
            throw new \OMV\Exception("Unexpected ACL snapshot response");
        }
        return $decoded;
    }

    private function runCli(array $args)
    {
        $cmd = new \OMV\System\Process("/usr/sbin/omv-aclbackup", $args);
        $cmd->setRedirect2to1();
        $cmd->execute($output);
        return implode("\n", $output);
    }
}
