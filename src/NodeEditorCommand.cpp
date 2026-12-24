//
// Created by Tony Horrobin on 14/11/2026.
//

#include "config/config.h"

#include "NodeEditorCommand.h"

#include <memory_resource>

#include "MemoryNodeLibrary.h"
#include "core/CommandSystem.h"
#include "io/StreamFactory.h"
#include "io/BackingStore.h"
#include "io/OutputStream.h"
#include "io/InputStream.h"
#include "core/Verification.h"
#include "core/TransactionLog.h"

namespace dag
{
    NodeEditorCommand::NodeEditorCommand(NodeEditorCommand *decoratee)
        :
    _decoratee(decoratee)
    {
        // Do nothing.
    }

    void NodeEditorCommand::reset()
    {
    }

    void NodeEditorCommand::configure(dagbase::ConfigurationElement &config)
    {
        if (verification())
        {
            verification()->configure(config);
        }
    }

    dagbase::Status NodeEditorCommand::undo()
    {
        return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
    }

    dagbase::Status NodeEditorCommand::redo(dagbase::TransactionLog& log)
    {
        return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
    }

    dagbase::Status NodeEditorCommand::makeItSo(dagbase::TransactionLog& log)
    {
        switch (cmd)
        {
        case COMMAND_NOP:
            return dagbase::Status{dagbase::Status::STATUS_OK};
        case COMMAND_CREATE_NODE:
        {
            log.addArgument(nodeClass);
            log.addArgument(nodeName);
            return nodeEditor()->createNode(nodeClass, nodeName);
        }
        case COMMAND_CONNECT:
        {
            return nodeEditor()->connect(fromPort, toPort);
        }
        case COMMAND_DISCONNECT:
        {
            return nodeEditor()->disconnect(signalPath);
        }
        case COMMAND_SELECT:
        {
            dag::SelectionInterface::Cont a;

            for (auto id : selection)
            {
                if (auto node = nodeEditor()->activeGraph()->node(id); node)
                {
                    a.emplace(node);
                }
            }

            return nodeEditor()->select(selectionMode, a);
        }
        case COMMAND_CREATE_CHILD:
        {
            return nodeEditor()->createChild();
        }
        case COMMAND_SET_ACTIVE_GRAPH:
        {
            return nodeEditor()->setActiveGraph(graphChildPath);
        }
        case COMMAND_DELETE_NODE:
        {
            return nodeEditor()->deleteNode(nodeId);
        }
        case COMMAND_COPY_NODE:
        {
            return nodeEditor()->copyNodes();
        }
        case COMMAND_COMPARE_NODES:
        {
            return nodeEditor()->compareNodes(cmpFlags);
        }
        case COMMAND_CREATE_TEMPLATE:
        {
            return nodeEditor()->createTemplate(nodeClass);
        }
        case COMMAND_BROWSE_DOWN:
        {
            return nodeEditor()->browseDown();
        }
        case COMMAND_BROWSE_UP:
        {
            return nodeEditor()->browseUp();
        }
        case COMMAND_SET_POSITION:
        {
            auto node = nodeEditor()->activeGraph()->node(nodeId);
            if (node)
            {
                node->setPosition(position[0], position[1]);
                return dagbase::Status{dagbase::Status::STATUS_OK};
            }
            break;
        }
        case COMMAND_SAVE:
        {
            dagbase::DebugPrinter printer;
            std::ostringstream sstr;
            printer.setStr(&sstr);
            nodeEditor()->activeGraph()->toLua(printer);
            auto actualStatus = nodeEditor()->save(printer);
            str = sstr.str();

            return actualStatus;
        }
        case COMMAND_LOAD:
        {
            return nodeEditor()->load(filename.c_str());
        }
        case COMMAND_SERIALISE:
        {
            auto backingStore = dagbase::createBackingStore("FileBackingStore");
            if (!backingStore)
            {
                return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
            }
            dagbase::OutputStream* ostr = dagbase::createOutputStream("TextFormat", *backingStore, filename.c_str());
            if (!ostr)
            {
                return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
            }
            dagbase::Lua lua;
            auto actualStatus = nodeEditor()->serialise(serialiseFormat,*ostr, lua);
            delete ostr;
            delete backingStore;
            return actualStatus;
        }
        case COMMAND_DESERIALISE:
        {
            auto backingStore = dagbase::createBackingStore("FileBackingStore");
            if (!backingStore)
                return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
            dagbase::Lua lua;
            dagbase::InputStream* istr = dagbase::createInputStream("TextFormat", *backingStore, filename.c_str());

            if (!istr)
                return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
            auto actualStatus =  nodeEditor()->deserialise(serialiseFormat, *istr, lua);
            delete istr;
            delete backingStore;
            return actualStatus;
        }
        case COMMAND_TOPO_SORT:
        {
            return nodeEditor()->topologicalSort(&actualOrder, &actualCycle);
        }
        case COMMAND_ADD_PORT:
        {
            return nodeEditor()->addPort(nodeId, portName, portDirection, portFlags, dagbase::Value(portValue.as<dagbase::Value>().value()));
        }
        case COMMAND_DELETE_PORT:
        {
            return nodeEditor()->deletePort(portId);
        }
        case COMMAND_SET_PORT_VALUE:
        {
            return nodeEditor()->setPortValue(portId, dagbase::Value(portValue.as<dagbase::Value>().value()));
        }
        case COMMAND_SET_NODE_ACTIVE:
        {
            return nodeEditor()->setNodeActive(nodeId, active);
        }
        case COMMAND_EVALUATE_GRAPH:
        {
            dagbase::NodeArray evalOrder, evalCycle;
            auto actualStatus = nodeEditor()->topologicalSort(&evalOrder, &evalCycle);
            if (actualStatus.status != dagbase::Status::STATUS_OK)
                return actualStatus;
            return nodeEditor()->evaluate(evalOrder);
        }
        case COMMAND_LOAD_SCRIPTS:
        {
            return nodeEditor()->loadScripts(filename);
        }
        case COMMAND_ATTACH_SCRIPT:
        {
            return nodeEditor()->attachScript(funcName);
        }
        default:
            return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};// << "Got into an unhandled command " << commandToString(_cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    void NodeEditorCommand::dispatch(dagbase::CommandSystem &cmdSys, std::uint32_t opcode, dagbase::Lua &lua)
    {
        dagbase::Status status{dagbase::Status::STATUS_UNKNOWN};

        switch (opcode)
        {
            case COMMAND_CREATE_NODE:
            {
                if (lua.top()<3)
                {
                    luaL_error(lua.get(), "Expected 3 arguments, got %d", lua_gettop(lua.get()));
                }

                std::string nodeClass;
                std::string nodeName;

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    nodeClass = arg1.asString();
                }

                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    nodeName = arg2.asString();
                }

                createNode(cmdSys, nodeClass, nodeName);

                break;
            }
            default:
                lua.raiseError(dagbase::Lua::InvalidArgument) << "Unknown opcode: " << opcode;
                break;
        }
    }

    dagbase::Status createNode(dagbase::CommandSystem &cmdSys, const std::string &nodeClass,
                               const std::string &nodeName)
    {
        auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_CREATE_NODE));
        if (cmd)
        {
            cmd->nodeClass = nodeClass;
            cmd->nodeName = nodeName;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_CREATE_NODE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
    }

    dagbase::Status connect(dagbase::CommandSystem& cmdSys, dagbase::PortID fromPort, dagbase::PortID toPort)
    {
        auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_CONNECT));
        if (cmd)
        {
            cmd->fromPort = fromPort;
            cmd->toPort = toPort;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_CONNECT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status disconnect(dagbase::CommandSystem &cmdSys, dagbase::SignalPathID signalPath,
        dagbase::PortID fromPort, dagbase::PortID toPort)
    {
        auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_DISCONNECT));
        if (cmd)
        {
            cmd->signalPath = signalPath;
            cmd->fromPort = fromPort;
            cmd->toPort = toPort;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_DISCONNECT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status select(dagbase::CommandSystem &cmdSys, dag::NodeEditorInterface::SelectionMode mode,
        const dag::NodeIDArray &selection)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SELECT)); cmd)
        {
            cmd->selectionMode = mode;
            cmd->selection = selection;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_SELECT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status loadScripts(dagbase::CommandSystem &cmdSys, const std::string &filename)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_LOAD_SCRIPTS)); cmd)
        {
            cmd->filename = filename;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_LOAD_SCRIPTS, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status attachScript(dagbase::CommandSystem &cmdSys, const std::string &funcName)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_ATTACH_SCRIPT)); cmd)
        {
            cmd->funcName = funcName;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_ATTACH_SCRIPT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status serialise(dagbase::CommandSystem &cmdSys, const std::string &filename,
        dag::NodeEditorLive::SerialiseFormat format)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SERIALISE)); cmd)
        {
            cmd->filename = filename;
            cmd->serialiseFormat = format;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_SERIALISE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status deserialise(dagbase::CommandSystem &cmdSys, const std::string &filename,
        dag::NodeEditorLive::SerialiseFormat format)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_DESERIALISE)); cmd)
        {
            cmd->filename = filename;
            cmd->serialiseFormat = format;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_DESERIALISE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status createTemplate(dagbase::CommandSystem &cmdSys, const std::string &nodeClass)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_CREATE_TEMPLATE)); cmd)
        {
            cmd->nodeClass = nodeClass;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_CREATE_TEMPLATE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status evaluateGraph(dagbase::CommandSystem &cmdSys)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_EVALUATE_GRAPH)); cmd)
        {
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_EVALUATE_GRAPH, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status compareNodes(dagbase::CommandSystem &cmdSys, dagbase::ComparisonFlags cmpFlags)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_COMPARE_NODES)); cmd)
        {
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_COMPARE_NODES, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status setPortValue(dagbase::CommandSystem &cmdSys, dagbase::PortID portId, const dagbase::Variant& portValue)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SET_PORT_VALUE)); cmd)
        {
            cmd->portId = portId;
            cmd->portValue = portValue;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_SET_PORT_VALUE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status topoSort(dagbase::CommandSystem &cmdSys, dagbase::NodeArray &order, dagbase::NodeArray &cycle)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_TOPO_SORT)); cmd)
        {
            auto status = cmdSys.makeItSo(NodeEditorCommand::COMMAND_TOPO_SORT, cmd);
            order = cmd->actualOrder;
            cycle = cmd->actualCycle;
            return status;
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status addPort(dagbase::CommandSystem &cmdSys, dagbase::NodeID nodeId, const std::string& portName,
                            dagbase::PortDirection::Direction portDirection, dagbase::Port::PortFlags portFlags, const dagbase::Variant &portValue)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_ADD_PORT)); cmd)
        {
            cmd->nodeId = nodeId;
            cmd->portName = portName;
            cmd->portDirection = portDirection;
            cmd->portFlags = portFlags;
            cmd->portValue = portValue;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_ADD_PORT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status deletePort(dagbase::CommandSystem &cmdSys, dagbase::PortID portId)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_DELETE_PORT)); cmd)
        {
            cmd->portId = portId;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_DELETE_PORT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status createChild(dagbase::CommandSystem &cmdSys)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_CREATE_CHILD)); cmd)
        {
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_CREATE_CHILD, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status deleteNode(dagbase::CommandSystem &cmdSys, dagbase::NodeID nodeId)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_DELETE_NODE)); cmd)
        {
            cmd->nodeId = nodeId;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_DELETE_NODE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status browseDown(dagbase::CommandSystem &cmdSys)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_BROWSE_DOWN)); cmd)
        {
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_BROWSE_DOWN, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status browseUp(dagbase::CommandSystem &cmdSys)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_BROWSE_UP)); cmd)
        {
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_BROWSE_UP, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status copyNode(dagbase::CommandSystem &cmdSys, dagbase::NodeID nodeId)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_COPY_NODE)); cmd)
        {
            cmd->nodeId = nodeId;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_COPY_NODE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status setNodePosition(dagbase::CommandSystem &cmdSys, dagbase::NodeID nodeId, float position[2])
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SET_POSITION)); cmd)
        {
            cmd->nodeId = nodeId;
            cmd->position[0] = position[0];
            cmd->position[1] = position[1];
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_SET_POSITION, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status save(dagbase::CommandSystem &cmdSys)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SAVE)); cmd)
        {
            auto status = cmdSys.makeItSo(NodeEditorCommand::COMMAND_SAVE, cmd);

            return status;
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status load(dagbase::CommandSystem &cmdSys, const std::string &filename)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_LOAD)); cmd)
        {
            cmd->filename = filename;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_LOAD, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status setActiveGraph(dagbase::CommandSystem &cmdSys, const dag::NodeEditorLive::GraphChildPath& path)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SET_ACTIVE_GRAPH)); cmd)
        {
            cmd->graphChildPath = path;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_SET_ACTIVE_GRAPH, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status setNodeActive(dagbase::CommandSystem &cmdSys, dagbase::NodeID nodeId, dagbase::Node::Active active)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_SET_NODE_ACTIVE)); cmd)
        {
            cmd->nodeId = nodeId;
            cmd->active = active;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_SET_NODE_ACTIVE, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }
}
