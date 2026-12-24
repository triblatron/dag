//
// Created by Tony Horrobin on 14/11/2026.
//

#pragma once

#include "config/Export.h"
#include "core/Command.h"

#include "util/enums.h"
#include "NodeEditorLive.h"
#include "core/CommandSystem.h"

namespace dagbase
{
    class CommandSystem;
}

namespace dag
{
    class DAG_API NodeEditorCommand : public dagbase::Command
    {
    public:
        enum Command : std::uint32_t
        {
            COMMAND_UNKNOWN,
            COMMAND_NOP,
            COMMAND_CREATE_NODE,
            COMMAND_CONNECT,
            COMMAND_DISCONNECT,
            COMMAND_SELECT,
            COMMAND_CREATE_CHILD,
            COMMAND_SET_ACTIVE_GRAPH,
            COMMAND_DELETE_NODE,
            COMMAND_COPY_NODE,
            COMMAND_COMPARE_NODES,
            COMMAND_CREATE_TEMPLATE,
            COMMAND_BROWSE_DOWN,
            COMMAND_BROWSE_UP,
            COMMAND_SET_POSITION,
            COMMAND_SAVE,
            COMMAND_LOAD,
            COMMAND_SERIALISE,
            COMMAND_DESERIALISE,
            COMMAND_TOPO_SORT,
            COMMAND_ADD_PORT,
            COMMAND_DELETE_PORT,
            COMMAND_SET_PORT_VALUE,
            COMMAND_SET_NODE_ACTIVE,
            COMMAND_EVALUATE_GRAPH,
            COMMAND_LOAD_SCRIPTS,
            COMMAND_ATTACH_SCRIPT,
            COMMAND_RECORD,
            COMMAND_PLAYBACK
        };

    public:
        explicit NodeEditorCommand(NodeEditorCommand* decoratee);

        void setNodeEditor(dag::NodeEditorLive* nodeEditor)
        {
            _nodeEditor = nodeEditor;
            if (_decoratee)
            {
                _decoratee->setNodeEditor(_nodeEditor);
            }
        }

        NodeEditorLive* nodeEditor()
        {
            return _nodeEditor;
        }

        void reset() override;

        void configure(dagbase::ConfigurationElement& config) override;

        dagbase::Status undo() override;

        dagbase::Status redo(dagbase::TransactionLog& log) override;

        dagbase::Status makeItSo(dagbase::TransactionLog& log) override;

        static const char* commandToString(Command value)
        {
            switch (value)
            {
                ENUM_NAME(COMMAND_UNKNOWN)
                ENUM_NAME(COMMAND_NOP)
                ENUM_NAME(COMMAND_CREATE_NODE)
                ENUM_NAME(COMMAND_CONNECT)
                ENUM_NAME(COMMAND_DISCONNECT)
                ENUM_NAME(COMMAND_SELECT)
                ENUM_NAME(COMMAND_CREATE_CHILD)
                ENUM_NAME(COMMAND_SET_ACTIVE_GRAPH)
                ENUM_NAME(COMMAND_DELETE_NODE)
                ENUM_NAME(COMMAND_COPY_NODE)
                ENUM_NAME(COMMAND_COMPARE_NODES)
                ENUM_NAME(COMMAND_CREATE_TEMPLATE)
                ENUM_NAME(COMMAND_BROWSE_DOWN)
                ENUM_NAME(COMMAND_BROWSE_UP)
                ENUM_NAME(COMMAND_SET_POSITION)
                ENUM_NAME(COMMAND_SAVE)
                ENUM_NAME(COMMAND_LOAD)
                ENUM_NAME(COMMAND_SERIALISE)
                ENUM_NAME(COMMAND_DESERIALISE)
                ENUM_NAME(COMMAND_TOPO_SORT)
                ENUM_NAME(COMMAND_ADD_PORT)
                ENUM_NAME(COMMAND_DELETE_PORT)
                ENUM_NAME(COMMAND_SET_PORT_VALUE)
                ENUM_NAME(COMMAND_SET_NODE_ACTIVE)
                ENUM_NAME(COMMAND_EVALUATE_GRAPH)
                ENUM_NAME(COMMAND_LOAD_SCRIPTS)
                ENUM_NAME(COMMAND_ATTACH_SCRIPT)
                ENUM_NAME(COMMAND_RECORD)
                ENUM_NAME(COMMAND_PLAYBACK)
            }

            return "<error>";
        }

        static Command parseCommand(const char* str)
        {
            TEST_ENUM(COMMAND_UNKNOWN, str)
            TEST_ENUM(COMMAND_NOP, str)
            TEST_ENUM(COMMAND_CREATE_NODE, str)
            TEST_ENUM(COMMAND_CONNECT, str)
            TEST_ENUM(COMMAND_DISCONNECT, str)
            TEST_ENUM(COMMAND_SELECT, str)
            TEST_ENUM(COMMAND_CREATE_CHILD, str)
            TEST_ENUM(COMMAND_SET_ACTIVE_GRAPH, str)
            TEST_ENUM(COMMAND_DELETE_NODE, str)
            TEST_ENUM(COMMAND_COPY_NODE, str)
            TEST_ENUM(COMMAND_COMPARE_NODES, str)
            TEST_ENUM(COMMAND_CREATE_TEMPLATE, str)
            TEST_ENUM(COMMAND_BROWSE_DOWN, str)
            TEST_ENUM(COMMAND_BROWSE_UP, str)
            TEST_ENUM(COMMAND_SET_POSITION, str)
            TEST_ENUM(COMMAND_SAVE, str)
            TEST_ENUM(COMMAND_LOAD, str)
            TEST_ENUM(COMMAND_SERIALISE, str)
            TEST_ENUM(COMMAND_DESERIALISE, str)
            TEST_ENUM(COMMAND_TOPO_SORT, str)
            TEST_ENUM(COMMAND_ADD_PORT, str)
            TEST_ENUM(COMMAND_DELETE_PORT, str)
            TEST_ENUM(COMMAND_SET_PORT_VALUE, str)
            TEST_ENUM(COMMAND_SET_NODE_ACTIVE, str)
            TEST_ENUM(COMMAND_EVALUATE_GRAPH, str)
            TEST_ENUM(COMMAND_LOAD_SCRIPTS, str)
            TEST_ENUM(COMMAND_ATTACH_SCRIPT, str)
            TEST_ENUM(COMMAND_RECORD, str)
            TEST_ENUM(COMMAND_PLAYBACK, str)

            return COMMAND_UNKNOWN;
        }


        NodeEditorCommand* clone() const override
        {
            return new NodeEditorCommand(*this);
        }

        void setDecoratee(NodeEditorCommand* decoratee)
        {
            _decoratee = decoratee;
        }

        NodeEditorCommand* decoratee()
        {
            return _decoratee;
        }

        static void dispatch(dagbase::CommandSystem& cmdSys, std::uint32_t opcode, dagbase::Lua& lua);
    public:
        Command cmd{COMMAND_UNKNOWN};
        using NodeIDArray = std::vector<dagbase::NodeID>;
        NodeIDArray selection;
        std::string nodeClass;
        std::string nodeName;
        dagbase::PortID fromPort{ dagbase::PortID::INVALID_ID };
        dagbase::PortID toPort{ dagbase::PortID::INVALID_ID };
        dagbase::SignalPathID signalPath{ dagbase::SignalPathID::INVALID_ID };
        dagbase::NodeID nodeId;
        dagbase::NodeID otherNodeId;
        dag::NodeEditorInterface::SelectionMode selectionMode{ dag::NodeEditorInterface::SELECTION_UNKNOWN };
        dag::NodeEditorLive::GraphChildPath graphChildPath;
        std::string filename;
        std::vector<std::pair<dagbase::NodeID, dagbase::NodeID>> order;
        std::vector<dagbase::NodeID> cycle;
        float position[2]{};
        dagbase::ComparisonFlags cmpFlags{dagbase::CMP_NONE};
        dag::NodeEditorLive::SerialiseFormat serialiseFormat{dag::NodeEditorLive::SERIALISE_OBJECT_GRAPH};
        dagbase::PortID portId{dagbase::PortID::INVALID_ID};
        std::string portName;
        dagbase::PortDirection::Direction portDirection{dagbase::PortDirection::DIR_UNKNOWN};
        dagbase::Port::PortFlags portFlags{dagbase::Port::FLAGS_NONE};
        dagbase::Variant portValue;
        dagbase::Node::Active active{dagbase::Node::ACTIVE_ON};
        std::string funcName;
        dagbase::NodeArray actualOrder;
        dagbase::NodeArray actualCycle;
        std::string str;
    private:
        NodeEditorLive* _nodeEditor{nullptr};
        NodeEditorCommand* _decoratee{nullptr};
    };
    using NodeIDArray = std::vector<dagbase::NodeID>;

    dagbase::Status DAG_API createNode(dagbase::CommandSystem& cmdSys, const std::string& nodeClass, const std::string& nodeName);
    dagbase::Status DAG_API connect(dagbase::CommandSystem& cmdSys, dagbase::PortID fromPort, dagbase::PortID toPort);
    dagbase::Status DAG_API disconnect(dagbase::CommandSystem& cmdSys, dagbase::SignalPathID signalPath, dagbase::PortID fromPort, dagbase::PortID toPort);
    dagbase::Status DAG_API select(dagbase::CommandSystem& cmdSys, dag::NodeEditorInterface::SelectionMode mode, const dag::NodeIDArray & selection);
    dagbase::Status DAG_API loadScripts(dagbase::CommandSystem& cmdSys, const std::string& filename);
    dagbase::Status DAG_API attachScript(dagbase::CommandSystem& cmdSys, const std::string& funcName);
    dagbase::Status DAG_API serialise(dagbase::CommandSystem& cmdSys, const std::string& filename, dag::NodeEditorLive::SerialiseFormat format);
    dagbase::Status DAG_API deserialise(dagbase::CommandSystem& cmdSys, const std::string& filename, dag::NodeEditorLive::SerialiseFormat format);
    dagbase::Status DAG_API createTemplate(dagbase::CommandSystem& cmdSys, const std::string& nodeClass);
    dagbase::Status DAG_API evaluateGraph(dagbase::CommandSystem& cmdSys);
    dagbase::Status DAG_API compareNodes(dagbase::CommandSystem& cmdSys, dagbase::ComparisonFlags cmpFlags);
    dagbase::Status DAG_API setPortValue(dagbase::CommandSystem& cmdSys, dagbase::PortID portId, const dagbase::Variant& portValue);
    dagbase::Status DAG_API setNodeActive(dagbase::CommandSystem& cmdSys, dagbase::NodeID nodeId, dagbase::Node::Active active);
    dagbase::Status DAG_API topoSort(dagbase::CommandSystem& cmdSys, dagbase::NodeArray& order, dagbase::NodeArray& cycle);
    dagbase::Status DAG_API addPort(dagbase::CommandSystem& cmdSys, dagbase::NodeID nodeId, const std::string& portName, dagbase::PortDirection::Direction portDirection, dagbase::Port::PortFlags portFlags, const
                                    dagbase::Variant &portValue);
    dagbase::Status DAG_API deletePort(dagbase::CommandSystem& cmdSys, dagbase::PortID portId);
    dagbase::Status DAG_API createChild(dagbase::CommandSystem& cmdSys);
    dagbase::Status DAG_API deleteNode(dagbase::CommandSystem& cmdSys, dagbase::NodeID nodeId);
    dagbase::Status DAG_API browseDown(dagbase::CommandSystem& cmdSys);
    dagbase::Status DAG_API browseUp(dagbase::CommandSystem& cmdSys);
    dagbase::Status DAG_API copyNode(dagbase::CommandSystem& cmdSys, dagbase::NodeID nodeId);
    dagbase::Status DAG_API setNodePosition(dagbase::CommandSystem& cmdSys, dagbase::NodeID nodeId, float position[2]);
    dagbase::Status DAG_API save(dagbase::CommandSystem& cmdSys);
    dagbase::Status DAG_API load(dagbase::CommandSystem& cmdSys, const std::string& filename);
    dagbase::Status DAG_API setActiveGraph(dagbase::CommandSystem& cmdSys, const dag::NodeEditorLive::GraphChildPath& path);

}
