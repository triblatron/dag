root=
{
	cases=
	{
		--~ {
			--~ name="Load an Graph with one Node and copy it",
			--~ subs=
			--~ {
				--~ {
					--~ commandIndex=0,
					--~ name="filename",
					--~ value="etc/tests/NodeEditorLive/OneNode.txt",
				--~ },
				--~ {
					--~ commandIndex=1,
					--~ name="selection",
					--~ value=
					--~ {
						--~ typeIndex="TYPE_VALUE",
						--~ valueType="TYPE_VECTOR",
						--~ value=
						--~ {
							--~ {
								--~ typeIndex="TYPE_VALUE",
								--~ valueType="TYPE_UINT32",
								--~ value=0,
							--~ },
						--~ },
					--~ },
				--~ },
			--~ },
			--~ assertions=
			--~ {
				--~ {
					--~ commandIndex=0,
					--~ assertionIndex=0,
					--~ value=1,
				--~ },
				--~ {
					--~ commandIndex=2,
					--~ assertionIndex=0,
					--~ value=2,
				--~ },
			--~ },
		--~ },
		--~ {
			--~ name="Load an Graph with connected Nodes and copy them",
			--~ subs=
			--~ {
				--~ {
					--~ commandIndex=0,
					--~ name="filename",
					--~ value="etc/tests/NodeEditorLive/ConnectedNodes.txt",
				--~ },
				--~ {
					--~ commandIndex=1,
					--~ name="selection",
					--~ value=
					--~ {
						--~ typeIndex="TYPE_VALUE",
						--~ valueType="TYPE_VECTOR",
						--~ value=
						--~ {
							--~ {
								--~ typeIndex="TYPE_VALUE",
								--~ valueType="TYPE_UINT32",
								--~ value=0,
							--~ },
							--~ {
								--~ typeIndex="TYPE_VALUE",
								--~ valueType="TYPE_UINT32",
								--~ value=1,
							--~ },
						--~ },
					--~ },
				--~ },
			--~ },
			--~ assertions=
			--~ {
				--~ {
					--~ commandIndex=0,
					--~ assertionIndex=0,
					--~ value=2,
				--~ },
				--~ {
					--~ commandIndex=2,
					--~ assertionIndex=0,
					--~ value=4,
				--~ },
			--~ },
		--~ },
		--~ {
			--~ name="Load an Graph with a child Graph and copy it",
			--~ subs=
			--~ {
				--~ {
					--~ commandIndex=0,
					--~ name="filename",
					--~ value="etc/tests/NodeEditorLive/ChildNode.txt",
				--~ },
				--~ {
					--~ commandIndex=1,
					--~ name="selection",
					--~ value=
					--~ {
						--~ typeIndex="TYPE_VALUE",
						--~ valueType="TYPE_VECTOR",
						--~ value=
						--~ {
							--~ {
								--~ typeIndex="TYPE_VALUE",
								--~ valueType="TYPE_UINT32",
								--~ value=5,
							--~ },
						--~ },
					--~ },
				--~ },
			--~ },
			--~ assertions=
			--~ {
				--~ {
					--~ commandIndex=0,
					--~ assertionIndex=0,
					--~ value=3,
				--~ },
				--~ {
					--~ commandIndex=2,
					--~ assertionIndex=0,
					--~ value=6,
				--~ },
			--~ },
		--~ },
		{
			name="Load an Graph with a nested child Graph and copy it",
			subs=
			{
				{
					commandIndex=0,
					name="filename",
					value="etc/tests/NodeEditorLive/NestedChildGraph.txt",
				},
				{
					commandIndex=1,
					name="selection",
					value=
					{
						typeIndex="TYPE_VALUE",
						valueType="TYPE_VECTOR",
						value=
						{
							{
								typeIndex="TYPE_VALUE",
								valueType="TYPE_UINT32",
								value=5,
							},
						},
					},
				},
			},
			assertions=
			{
				{
					commandIndex=0,
					assertionIndex=0,
					value=3,
				},
				{
					commandIndex=2,
					assertionIndex=0,
					value=6,
				},
			},
		},
		{
			name="Load an Graph with a connnected nested child Graph and copy it",
			subs=
			{
				{
					commandIndex=0,
					name="filename",
					value="etc/tests/NodeEditorLive/ConnectedNestedChildGraph.txt",
				},
				{
					commandIndex=1,
					name="selection",
					value=
					{
						typeIndex="TYPE_VALUE",
						valueType="TYPE_VECTOR",
						value=
						{
							{
								typeIndex="TYPE_VALUE",
								valueType="TYPE_UINT32",
								value=5,
							},
						},
					},
				},
			},
			assertions=
			{
				{
					commandIndex=0,
					assertionIndex=0,
					value=3,
				},
				{
					commandIndex=2,
					assertionIndex=0,
					value=6,
				},
			},
		},
		{
			name="Load an Graph with multiple child Graphs and copy it",
			subs=
			{
				{
					commandIndex=0,
					name="filename",
					value="etc/tests/NodeEditorLive/MultipleChildren.txt",
				},
				{
					commandIndex=1,
					name="selection",
					value=
					{
						typeIndex="TYPE_VALUE",
						valueType="TYPE_VECTOR",
						value=
						{
							{
								typeIndex="TYPE_VALUE",
								valueType="TYPE_UINT32",
								value=8,
							},
						},
					},
				},
			},
			assertions=
			{
				{
					commandIndex=0,
					assertionIndex=0,
					value=6,
				},
				{
					commandIndex=2,
					assertionIndex=0,
					value=9,
				},
			},
		},
	},
	items=
	{
		{
			cmd="COMMAND_DESERIALISE",
			serialiseFormat="SERIALISE_FLAT",
			filename="",
			assertions=
			{
				{
					path="activeGraph.numNodes",
					value=0,
				},
			},			
		},
		{
			cmd="COMMAND_SELECT",
			selection=
			{
			},
			selectionMode="SELECTION_SET",
			assertions=
			{
			},
		},
		{
			cmd="COMMAND_COPY_NODE",
			assertions=
			{
				{
					path="activeGraph.numNodes",
					value=0,
				},
			},
		},
	},
}
