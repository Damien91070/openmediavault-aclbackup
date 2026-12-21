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
        $this->registerMethod("getBackups");
        $this->registerMethod("deleteBackup");
        $this->registerMethod("simulateBackup");
        $this->registerMethod("importBackup");
        $this->registerMethod("downloadBackup");
        $this->registerMethod("prepareDownload", null, ["allowlist" => ["download"]]);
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

    public function getBackups($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        $this->validateMethodParams($params, "rpc.common.getlist");
        $rows = json_decode_safe($this->runCli(["backups", "--output-dir", "/var/lib/openmediavault/aclbackup"]), true);
        return $this->applyFilter($rows, $params["start"], $params["limit"], $params["sortfield"], $params["sortdir"]);
    }

    public function deleteBackup($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        if (!isset($params["file"]) || !is_string($params["file"]) ||
            !preg_match('/^(ACL-|acl-)[^\\/]+$/D', $params["file"])) {
            throw new \OMV\Exception("Invalid backup filename");
        }
        return json_decode_safe($this->runCli(["delete", "--output-dir", "/var/lib/openmediavault/aclbackup", "--", $params["file"]]), true);
    }

    public function simulateBackup($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        if (!isset($params["uuid"], $params["file"]) || !is_string($params["uuid"]) || !is_string($params["file"]) ||
            !preg_match("/^[0-9a-fA-F-]{36}$/D", $params["uuid"]) || $params["file"] === "") {
            throw new \OMV\Exception("Invalid simulation parameters");
        }
        return json_decode_safe($this->runCli(["simulate", "--uuid", $params["uuid"], "--output-dir", "/var/lib/openmediavault/aclbackup", "--", $params["file"]]), true);
    }

    public function importBackup($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        if (!isset($params["uuid"], $params["content"]) || !is_string($params["uuid"]) ||
            !is_string($params["content"]) || strlen($params["content"]) > 45 * 1024 * 1024 ||
            strlen($params["content"]) === 0) {
            throw new \OMV\Exception("Select a share and a nonempty file within the transfer limit");
        }
        if (!preg_match("/^[0-9a-fA-F-]{36}$/D", $params["uuid"])) {
            throw new \OMV\Exception("Select a valid shared folder");
        }
        $content = $params["content"];
        if (($params["encoding"] ?? "") === "base64") {
            $content = base64_decode($content, true);
        }
        if ($content === false || strlen($content) === 0 || strlen($content) > 32 * 1024 * 1024) {
            throw new \OMV\Exception("Invalid file or decoded file exceeds 32 MiB");
        }
        $tmp = tempnam("/var/lib/openmediavault/aclbackup", ".import-");
        if ($tmp === false) {
            throw new \OMV\Exception("Cannot create import file");
        }
        try {
            chmod($tmp, 0600);
            if (file_put_contents($tmp, $content) !== strlen($content)) {
                throw new \OMV\Exception("Cannot write import file");
            }
            return json_decode_safe($this->runCli(["import", "--uuid", $params["uuid"], "--output-dir", "/var/lib/openmediavault/aclbackup", "--", $tmp]), true);
        } finally {
            unlink($tmp);
        }
    }

    public function downloadBackup($params, $context)
    {
        $this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
        if (!isset($params["file"]) || !is_string($params["file"])) {
            throw new \OMV\Exception("Select a backup");
        }
        return json_decode_safe($this->runCli(["download", "--output-dir", "/var/lib/openmediavault/aclbackup", "--", $params["file"]]), true);
    }

    public function prepareDownload($params, $context)
    {
        $result = $this->downloadBackup($params, $context);
        $content = base64_decode($result["content"], true);
        $dir = "/var/lib/openmediavault/aclbackup-download";
        if ($content === false || !is_dir($dir) || is_link($dir)) {
            throw new \OMV\Exception("Download staging unavailable");
        }
        // Remove abandoned staged downloads after 24 hours.
        foreach (new \FilesystemIterator($dir, \FilesystemIterator::SKIP_DOTS) as $entry) {
            if (!$entry->isLink() && $entry->isFile() &&
                $entry->getOwner() === 0 &&
                preg_match('/^acl-[a-zA-Z0-9]+$/D', $entry->getFilename()) &&
                $entry->getMTime() < time() - 86400) {
                @unlink($entry->getPathname());
            }
        }
        $tmp = tempnam($dir, "acl-");
        if ($tmp === false || dirname($tmp) !== $dir) {
            if ($tmp !== false) unlink($tmp);
            throw new \OMV\Exception("Cannot stage download");
        }
        try {
            if (file_put_contents($tmp, $content) !== strlen($content) ||
                !chgrp($tmp, "openmediavault-webgui") || !chmod($tmp, 0640)) {
                throw new \OMV\Exception("Cannot write download");
            }
            return ["filename" => $result["file"], "filepath" => $tmp, "unlink" => true,
                "headers" => ["Content-Type" => "application/octet-stream"]];
        } catch (\Throwable $e) {
            unlink($tmp);
            throw $e;
        }
    }

    private function runCli(array $args)
    {
        $cmd = new \OMV\System\Process("/usr/sbin/omv-aclbackup", $args);
        $cmd->setRedirect2to1();
        $cmd->execute($output);
        return implode("\n", $output);
    }
}
