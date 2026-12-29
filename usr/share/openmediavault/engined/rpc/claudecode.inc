<?php

/**
 * This file is part of openmediavault-claudecode.
 *
 * @license   https://www.gnu.org/licenses/gpl.html GPL Version 3
 * @author    spyrotsk
 * @copyright Copyright (c) 2026 spyrotsk
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

namespace Engined\Rpc;

class OMVRpcServiceClaudeCode extends \OMV\Rpc\ServiceAbstract
{
    private const HELPER = "/usr/sbin/omv-claude-code";
    private const UNIT = "claude-code-remote";

    public function getName()
    {
        return "ClaudeCode";
    }

    public function initialize()
    {
        $this->registerMethod("get");
        $this->registerMethod("set");
        $this->registerMethod("getUsers");
        $this->registerMethod("getStatus");
        $this->registerMethod("getLogs");
        $this->registerMethod("installBg");
        $this->registerMethod("uninstallBg");
        $this->registerMethod("restart");
    }

    private function getConfigObject()
    {
        $db = \OMV\Config\Database::getInstance();
        $object = $db->get("conf.service.claudecode");
        // An empty XML node is loaded as an empty string.
        if ($object->isEmpty("sharedfolders")) {
            $object->reset("sharedfolders");
        }
        return $object;
    }

    private function assertAdmin($context)
    {
        $this->validateMethodContext($context, [
            "role" => OMV_ROLE_ADMINISTRATOR
        ]);
    }

    public function get($params, $context)
    {
        $this->assertAdmin($context);
        $db = \OMV\Config\Database::getInstance();
        $object = $this->getConfigObject();
        $result = $object->getAssoc();
        $access = array_column(
            $result['sharedfolders']['sharedfolder'],
            "access",
            "sharedfolderref"
        );
        $names = [];
        $paths = [];
        foreach ($db->get("conf.system.sharedfolder") as $sfObject) {
            $uuid = $sfObject->get("uuid");
            if ($uuid === $result['sharedfolderref']) {
                continue;
            }
            $names[$uuid] = $sfObject->get("name");
            // The file system and the normalized path on it.
            $paths[$uuid] = $sfObject->get("mntentref") . "/";
            foreach (explode("/", $sfObject->get("reldirpath")) as $part) {
                if (!in_array($part, ["", "."], true)) {
                    $paths[$uuid] .= $part . "/";
                }
            }
        }
        // List all shared folders, so that the user sees what is hidden.
        $result['sharedfolders'] = [];
        foreach ($names as $uuid => $name) {
            // A shared folder can contain others or be the entire disk.
            $includes = [];
            if (1 === substr_count($paths[$uuid], "/")) {
                $includes[] = "/";
            }
            foreach ($paths as $otherUuid => $path) {
                if ($otherUuid !== $uuid && str_starts_with(
                    $path,
                    $paths[$uuid]
                )) {
                    $includes[] = $names[$otherUuid];
                }
            }
            $result['sharedfolders'][] = [
                "sharedfolderref" => $uuid,
                "name" => $name,
                "includes" => $includes,
                "access" => $access[$uuid] ?? "none"
            ];
        }
        return $result;
    }

    public function set($params, $context)
    {
        $this->assertAdmin($context);
        if (!in_array(
            $params['username'],
            array_column($this->getUsers([], $context), "value"),
            true
        )) {
            throw new \OMV\Exception(
                "The user '%s' can not be used to run Claude Code.",
                $params['username']
            );
        }
        $object = $this->getConfigObject();
        $paths = [];
        if (array_key_exists("sharedfolders", $params)) {
            // Only the visible folders are stored.
            $folders = [];
            foreach ($params['sharedfolders'] as $folder) {
                $uuid = $folder['sharedfolderref'];
                if (!in_array($folder['access'], ["ro", "rw"], true) ||
                        $uuid === $params['sharedfolderref']) {
                    continue;
                }
                // Throws an exception if the shared folder does not exist.
                $paths[$uuid] = \OMV\Rpc\Rpc::call("ShareMgmt", "getPath", [
                    "uuid" => $uuid
                ], $context);
                $folders[$uuid] = [
                    "sharedfolderref" => $uuid,
                    "access" => $folder['access']
                ];
            }
            $object->set("sharedfolders.sharedfolder", array_values($folders));
            unset($params['sharedfolders']);
        }
        // Skip the checks for disabled services, otherwise they could not
        // be stopped, and the setup could not be prepared.
        if (!empty($params['enable'])) {
            if (empty($params['sharedfolderref'])) {
                throw new \OMV\Exception("Please select a shared folder.");
            }
            $path = \OMV\Rpc\Rpc::call("ShareMgmt", "getPath", [
                "uuid" => $params['sharedfolderref']
            ], $context);
            $this->runHelper([
                "check",
                $params['username'],
                $path,
                $params['spawnmode'],
                ...array_values($paths)
            ]);
        }
        $object->setAssoc($params);
        \OMV\Config\Database::getInstance()->set($object);
        return $this->get([], $context);
    }

    /**
     * The dedicated user and all regular users with an own home directory.
     */
    public function getUsers($params, $context)
    {
        $this->assertAdmin($context);
        $result = [["value" => "claude-code", "text" => "claude-code"]];
        foreach (file("/etc/passwd", FILE_IGNORE_NEW_LINES) as $line) {
            $parts = explode(":", $line);
            if (7 !== count($parts)) {
                continue;
            }
            $uid = intval($parts[2]);
            $home = rtrim($parts[5], "/");
            if ($uid < 1000 || $uid >= 60000 || "" === $home ||
                    !is_dir($home) || fileowner($home) !== $uid) {
                continue;
            }
            $result[] = ["value" => $parts[0], "text" => $parts[0]];
        }
        return $result;
    }

    public function getStatus($params, $context)
    {
        $this->assertAdmin($context);
        return $this->runHelper(["status"]);
    }

    public function getLogs($params, $context)
    {
        $this->assertAdmin($context);
        $cmd = new \OMV\System\Process(
            "journalctl",
            "--unit=" . self::UNIT,
            "--lines=300",
            "--no-pager",
            "--output=short-iso"
        );
        $cmd->setRedirect2to1();
        $cmd->setQuiet();
        $cmd->execute($output);
        return $this->stripAnsi(implode("\n", $output));
    }

    public function installBg($params, $context)
    {
        $this->assertAdmin($context);
        return $this->runHelperBg("install");
    }

    public function uninstallBg($params, $context)
    {
        $this->assertAdmin($context);
        $db = \OMV\Config\Database::getInstance();
        if ($db->get("conf.service.claudecode")->get("enable")) {
            throw new \OMV\Exception(
                "Please disable the service and apply the changes first."
            );
        }
        return $this->runHelperBg("uninstall");
    }

    public function restart($params, $context)
    {
        $this->assertAdmin($context);
        $db = \OMV\Config\Database::getInstance();
        if (!$db->get("conf.service.claudecode")->get("enable")) {
            throw new \OMV\Exception("The service is not enabled.");
        }
        $systemCtl = new \OMV\System\SystemCtl(self::UNIT);
        $systemCtl->restart();
    }

    private function stripAnsi($text)
    {
        return preg_replace(
            "/\x1b(\[[0-9;?]*[ -\/]*[@-~]|\][^\x07\x1b]*(\x07|\x1b\\\\)?)/",
            "",
            $text
        );
    }

    private function runHelper(array $args)
    {
        $cmd = new \OMV\System\Process(
            self::HELPER,
            array_map("escapeshellarg", $args)
        );
        $cmd->setRedirect2to1();
        $cmd->setQuiet();
        $cmd->execute($output, $exitStatus);
        $text = $this->stripAnsi(implode("\n", $output));
        if (0 !== $exitStatus) {
            throw new \OMV\Exception("%s", $text);
        }
        return $text;
    }

    private function runHelperBg($action)
    {
        return $this->execBgProc(function (
            $bgStatusFilename,
            $bgOutputFilename
        ) use ($action) {
            $cmd = new \OMV\System\Process(self::HELPER, $action);
            $cmd->setRedirect2to1();
            if (0 !== ($exitStatus = $this->exec(
                $cmd,
                $output,
                $bgOutputFilename
            ))) {
                throw new \OMV\ExecException($cmd, $output, $exitStatus);
            }
        });
    }
}
