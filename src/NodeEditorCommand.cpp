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

    void NodeEditorCommand::registerCommand(dag::NodeEditorCommand::Command cmd, dagbase::CommandSystem& cmdSys, dag::NodeEditorLive *nodeEditor)
    {
        auto command = new dag::NodeEditorCommand(nullptr);
        command->setNodeEditor(nodeEditor);
        command->cmd = cmd;
        cmdSys.registerCommand(cmd, command);
    }

    void NodeEditorCommand::registerDispatch(dagbase::CommandSystem &cmdSys)
    {
        cmdSys.registerDispatch(COMMAND_NOP, COMMAND_ATTACH_SCRIPT+1, &dag::NodeEditorCommand::dispatch);
    }

    void NodeEditorCommand::registerCommands(dagbase::CommandSystem &cmdSys, dag::NodeEditorLive *nodeEditor)
    {
        registerCommand(COMMAND_NOP, cmdSys, nodeEditor);
        registerCommand(COMMAND_CREATE_NODE, cmdSys, nodeEditor);
        registerCommand(COMMAND_CONNECT, cmdSys, nodeEditor);
        registerCommand(COMMAND_DISCONNECT, cmdSys, nodeEditor);
        registerCommand(COMMAND_SELECT, cmdSys, nodeEditor);
        registerCommand(COMMAND_CREATE_CHILD, cmdSys, nodeEditor);
        registerCommand(COMMAND_SET_ACTIVE_GRAPH, cmdSys, nodeEditor);
        registerCommand(COMMAND_DELETE_NODE, cmdSys, nodeEditor);
        registerCommand(COMMAND_COPY_NODE, cmdSys, nodeEditor);
        registerCommand(COMMAND_COMPARE_NODES, cmdSys, nodeEditor);
        registerCommand(COMMAND_CREATE_TEMPLATE, cmdSys, nodeEditor);
        registerCommand(COMMAND_BROWSE_DOWN, cmdSys, nodeEditor);
        registerCommand(COMMAND_BROWSE_UP, cmdSys, nodeEditor);
        registerCommand(COMMAND_SET_POSITION, cmdSys, nodeEditor);
        registerCommand(COMMAND_SERIALISE, cmdSys, nodeEditor);
        registerCommand(COMMAND_DESERIALISE, cmdSys, nodeEditor);
        registerCommand(COMMAND_TOPO_SORT, cmdSys, nodeEditor);
        registerCommand(COMMAND_ADD_PORT, cmdSys, nodeEditor);
        registerCommand(COMMAND_DELETE_PORT, cmdSys, nodeEditor);
        registerCommand(COMMAND_SET_PORT_VALUE, cmdSys, nodeEditor);
        registerCommand(COMMAND_SET_NODE_ACTIVE, cmdSys, nodeEditor);
        registerCommand(COMMAND_EVALUATE_GRAPH, cmdSys, nodeEditor);
        registerCommand(COMMAND_LOAD_SCRIPTS, cmdSys, nodeEditor);
        registerCommand(COMMAND_ATTACH_SCRIPT, cmdSys, nodeEditor);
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
            log.addArgument(fromPort);
            log.addArgument(toPort);
            return nodeEditor()->connect(fromPort, toPort);
        }
        case COMMAND_DISCONNECT:
        {
            log.addArgument(signalPath);
            return nodeEditor()->disconnect(signalPath);
        }
        case COMMAND_SELECT:
        {
            dag::SelectionInterface::Cont a;

            log.addArgument(dagbase::Variant(std::uint32_t(selectionMode)));
            for (auto id : selection)
            {
                if (auto node = nodeEditor()->activeGraph()->node(id); node)
                {
                    log.addArgument(dagbase::Variant(std::uint32_t(id)));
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
            for (auto p : graphChildPath)
            {
                log.addArgument(dagbase::Variant(p));
            }
            return nodeEditor()->setActiveGraph(graphChildPath);
        }
        case COMMAND_DELETE_NODE:
        {
            log.addArgument(nodeId);
            return nodeEditor()->deleteNode(nodeId);
        }
        case COMMAND_COPY_NODE:
        {
            return nodeEditor()->copyNodes();
        }
        case COMMAND_COMPARE_NODES:
        {
            log.addArgument(dagbase::Variant(std::uint32_t(cmpFlags)));
            return nodeEditor()->compareNodes(cmpFlags);
        }
        case COMMAND_CREATE_TEMPLATE:
        {
            log.addArgument(nodeClass);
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
            log.addArgument(nodeId);
            log.addArgument(dagbase::Variant(dagbase::Value(position[0])));
            log.addArgument(dagbase::Variant(dagbase::Value(position[1])));
            auto node = nodeEditor()->activeGraph()->node(nodeId);
            if (node)
            {
                node->setPosition(position[0], position[1]);
                return dagbase::Status{dagbase::Status::STATUS_OK};
            }
            break;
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
            log.addArgument(dagbase::Variant(std::uint32_t(serialiseFormat)));
            log.addArgument(filename);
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
            log.addArgument(dagbase::Variant(std::uint32_t(serialiseFormat)));
            log.addArgument(filename);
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
            log.addArgument(nodeId);
            log.addArgument(portName);
            log.addArgument(dagbase::Variant(std::uint32_t(portDirection)));
            log.addArgument(dagbase::Variant(std::uint32_t(portFlags)));
            log.addArgument(portValue);
            return nodeEditor()->addPort(nodeId, portName, portDirection, portFlags, dagbase::Value(portValue.as<dagbase::Value>().value()));
        }
        case COMMAND_DELETE_PORT:
        {
            log.addArgument(portId);
            return nodeEditor()->deletePort(portId);
        }
        case COMMAND_SET_PORT_VALUE:
        {
            log.addArgument(portId);
            log.addArgument(portValue);

            return nodeEditor()->setPortValue(portId, dagbase::Value(portValue.as<dagbase::Value>().value()));
        }
        case COMMAND_SET_NODE_ACTIVE:
        {
            log.addArgument(nodeId);
            log.addArgument(dagbase::Variant(std::uint32_t(active)));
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
            log.addArgument(filename);
            return nodeEditor()->loadScripts(filename);
        }
        case COMMAND_ATTACH_SCRIPT:
        {
            log.addArgument(funcName);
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
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get())-1);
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
            case COMMAND_CONNECT:
            {
                if (lua.top()<3)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::PortID fromPort, toPort;

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    fromPort = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }

                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    toPort = arg2.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }

                connect(cmdSys, fromPort, toPort);
                break;
            }
            case COMMAND_DISCONNECT:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected >= 1 arguments, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::SignalPathID signalPath;

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    signalPath = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }

                disconnect(cmdSys, signalPath);

                break;
            }
            case COMMAND_SELECT:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected >= 1 arguments, got %d", lua_gettop(lua.get())-1);
                }

                NodeEditorLive::SelectionMode mode{NodeEditorLive::SELECTION_UNKNOWN};
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    mode = static_cast<NodeEditorLive::SelectionMode>(arg1.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }
                dagbase::NodeIDArray selectedNodes;
                // dagbase::printStack(lua.get());
                // The CommandSystem is the last item on the stack, so we want to stop before we get to it.
                for (int i=3; i<lua.top(); ++i)
                {
                    dagbase::Variant argN;
                    argN.fromLua(lua, i);
                    selectedNodes.emplace_back(argN.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }
                select(cmdSys, mode, selectedNodes);

                break;
            }
            case COMMAND_CREATE_CHILD:
            {
                createChild(cmdSys);
                break;
            }
            case COMMAND_SET_ACTIVE_GRAPH:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 1 argument, got %d", lua_gettop(lua.get())-1);
                }

                NodeEditorLive::GraphChildPath path;

                for (int i=2; i<lua.top(); ++i)
                {
                    dagbase::Variant argN;
                    argN.fromLua(lua, i);
                    if (argN.has_value())
                    {
                        path.emplace_back(argN.cast(dagbase::Variant::TYPE_UINT).asUint32());
                    }
                }
                setActiveGraph(cmdSys, path);
                break;
            }
            case COMMAND_DELETE_NODE:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 1 argument, got %d", lua_gettop(lua.get())-1);
                }
                dagbase::NodeID nodeId;
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    nodeId = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }
                deleteNode(cmdSys, nodeId);
                break;
            }
            case COMMAND_COPY_NODE:
            {
                copyNode(cmdSys);
                break;
            }
            case COMMAND_COMPARE_NODES:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 1 argument, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::ComparisonFlags cmpFlags{dagbase::CMP_NONE};

                dagbase::Variant arg1;

                arg1.fromLua(lua, 2);

                if (arg1.has_value())
                {
                    cmpFlags = static_cast<dagbase::ComparisonFlags>(arg1.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }

                compareNodes(cmdSys, cmpFlags);

                break;
            }
            case COMMAND_CREATE_TEMPLATE:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 1 argument, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                std::string nodeClass;
                if (arg1.has_value())
                {
                    nodeClass = arg1.asString();
                }

                createTemplate(cmdSys, nodeClass);

                break;
            }
            case COMMAND_BROWSE_DOWN:
            {
                browseDown(cmdSys);
                break;
            }
            case COMMAND_BROWSE_UP:
            {
                browseUp(cmdSys);
                break;
            }
            case COMMAND_SET_POSITION:
            {
                if (lua.top()<4)
                {
                    luaL_error(lua.get(), "Expected 3 arguments, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::NodeID nodeId;
                float position[2]{};
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    nodeId = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }
                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    auto value = arg2.as<dagbase::Value>();
                    position[0] = std::get<float>(value.value());
                }
                dagbase::Variant arg3;
                arg3.fromLua(lua, 4);
                if (arg3.has_value())
                {
                    auto value = arg3.as<dagbase::Value>();
                    position[1] = std::get<float>(value.value());
                }
                setNodePosition(cmdSys,nodeId,position);
                break;
            }
            case COMMAND_SERIALISE:
            {
                if (lua.top()<3)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get())-1);
                }

                NodeEditorLive::SerialiseFormat format{NodeEditorLive::SERIALISE_UNKNOWN};
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    format = static_cast<NodeEditorLive::SerialiseFormat>(arg1.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }
                std::string filename;
                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    filename = arg2.asString();
                }
                serialise(cmdSys, filename, format);
                break;
            }
            case COMMAND_DESERIALISE:
            {
                if (lua.top()<3)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get())-1);
                }

                NodeEditorLive::SerialiseFormat format{NodeEditorLive::SERIALISE_UNKNOWN};
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    format = static_cast<NodeEditorLive::SerialiseFormat>(arg1.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }
                std::string filename;
                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    filename = arg2.asString();
                }
                deserialise(cmdSys, filename, format);
                break;
            }
            case COMMAND_TOPO_SORT:
            {
                dagbase::NodeArray order, cycle;
                topoSort(cmdSys, order, cycle);
                break;
            }
            case COMMAND_ADD_PORT:
            {
                if (lua.top()<6)
                {
                    luaL_error(lua.get(), "Expected 5 arguments, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::NodeID nodeId;
                std::string portName;
                dagbase::PortDirection::Direction portDirection{dagbase::PortDirection::DIR_UNKNOWN};
                dagbase::Port::PortFlags portFlags{dagbase::Port::FLAGS_NONE};
                dagbase::Variant portValue;
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    nodeId = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }
                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    portName = arg2.asString();
                }
                dagbase::Variant arg3;
                arg3.fromLua(lua, 4);
                if (arg3.has_value())
                {
                    portDirection = static_cast<dagbase::PortDirection::Direction>(arg3.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }
                dagbase::Variant arg4;
                arg4.fromLua(lua, 5);
                if (arg4.has_value())
                {
                    portFlags = static_cast<dagbase::Port::PortFlags>(arg4.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }

                portValue.fromLua(lua, 6);

                addPort(cmdSys, nodeId, portName, portDirection, portFlags, portValue);

                break;
            }
            case COMMAND_DELETE_PORT:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 1 argument, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::PortID portId;
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    portId = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }

                deletePort(cmdSys, portId);

                break;
            }
            case COMMAND_SET_PORT_VALUE:
            {
                if (lua.top()<3)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::PortID portId;

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);

                if (arg1.has_value())
                {
                    portId = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }

                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (!arg2.has_value())
                {
                    luaL_error(lua.get(), "Expected a Variant for argument 2");
                }
                setPortValue(cmdSys, portId, arg2);

                break;
            }
            case COMMAND_SET_NODE_ACTIVE:
            {
                if (lua.top()<3)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get())-1);
                }

                dagbase::NodeID nodeId;
                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    nodeId = arg1.cast(dagbase::Variant::TYPE_UINT).asUint32();
                }
                dagbase::Node::Active active{dagbase::Node::ACTIVE_ON};
                dagbase::Variant arg2;
                arg2.fromLua(lua, 3);
                if (arg2.has_value())
                {
                    active = static_cast<dagbase::Node::Active>(arg2.cast(dagbase::Variant::TYPE_UINT).asUint32());
                }

                setNodeActive(cmdSys, nodeId, active);

                break;
            }
            case COMMAND_EVALUATE_GRAPH:
            {
                evaluateGraph(cmdSys);
                break;
            }
            case COMMAND_LOAD_SCRIPTS:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get()));
                }

                std::string filename;

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    filename = arg1.asString();
                }

                loadScripts(cmdSys, filename);

                break;
            }
            case COMMAND_ATTACH_SCRIPT:
            {
                if (lua.top()<2)
                {
                    luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get()));
                }

                std::string funcName;

                dagbase::Variant arg1;
                arg1.fromLua(lua, 2);
                if (arg1.has_value())
                {
                    funcName = arg1.asString();
                }

                attachScript(cmdSys, funcName);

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

    dagbase::Status disconnect(dagbase::CommandSystem &cmdSys, dagbase::SignalPathID signalPath)
    {
        auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_DISCONNECT));
        if (cmd)
        {
            cmd->signalPath = signalPath;
            return cmdSys.makeItSo(NodeEditorCommand::COMMAND_DISCONNECT, cmd);
        }

        return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
    }

    dagbase::Status select(dagbase::CommandSystem &cmdSys, dag::NodeEditorInterface::SelectionMode mode,
        const dagbase::NodeIDArray &selection)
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

    dagbase::Status copyNode(dagbase::CommandSystem &cmdSys)
    {
        if (auto cmd = static_cast<NodeEditorCommand*>(cmdSys.instantiateCommand(NodeEditorCommand::COMMAND_COPY_NODE)); cmd)
        {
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
