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

namespace Engined\Module;

class ClaudeCode extends \OMV\Engine\Module\ServiceAbstract implements \OMV\Engine\Notify\IListener, \OMV\Engine\Module\IServiceStatus
{
    public function getName()
    {
        return "claudecode";
    }

    public function getStatus()
    {
        $db = \OMV\Config\Database::getInstance();
        $object = $db->get("conf.service.claudecode");
        $systemCtl = new \OMV\System\SystemCtl("claude-code-remote");
        return [
            "name" => $this->getName(),
            "title" => gettext("Claude Code"),
            "enabled" => $object->get("enable"),
            "running" => $systemCtl->isActive()
        ];
    }

    /**
     * Mark the module as dirty if one of the used shared folders has been modified.
     */
    final public function onModifySharedFolder($type, $path, $object)
    {
        $db = \OMV\Config\Database::getInstance();
        $config = $db->get("conf.service.claudecode");
        $refs = [$config->get("sharedfolderref")];
        if (!$config->isEmpty("sharedfolders")) {
            $refs = array_merge($refs, array_column(
                $config->get("sharedfolders.sharedfolder"),
                "sharedfolderref"
            ));
        }
        if (in_array($object['uuid'], $refs, true)) {
            $this->setDirty();
        }
    }

    public function bindListeners(\OMV\Engine\Notify\Dispatcher $dispatcher)
    {
        $dispatcher->addListener(
            OMV_NOTIFY_MODIFY,
            "org.openmediavault.conf.service.claudecode",
            [$this, "setDirty"]
        );
        $dispatcher->addListener(
            OMV_NOTIFY_MODIFY,
            "org.openmediavault.conf.system.sharedfolder",
            [$this, "onModifySharedFolder"]
        );
    }
}
