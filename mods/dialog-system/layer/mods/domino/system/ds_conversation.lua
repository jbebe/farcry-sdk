-- DOMINO REFLECTION BOX START
--
-- <Display Category="Dialog" Text="DS Conversation"/>
--
-- <ControlIn  Name="Start"/>
-- <ControlIn  Name="Release"/>
-- <ControlIn  Name="End"/>
-- <DataIn     Name="Npc"      Type="Nomad|entity"/>
-- <DataIn     Name="Bank"     Type="Core|int"/>
-- <DataIn     Name="Mission"  Type="Core|string"/>
--
-- <ControlOut Name="Started"  Delayed="true"/>
-- <ControlOut Name="Ended"    Delayed="true"/>
--
-- DOMINO REFLECTION BOX END

-- A conversation with one NPC: his voice bank loaded until End or until the plugin breaks it off, and
-- the player's view held on him until Release or End. DS_Talking holds the running conversation's id,
-- which DS Say and DS Choice check.

DS_Conversation = {
};

function DS_Conversation:Create(cbox)
	-- left empty on purpose
end

function DS_Conversation:Init(cbox)
	if (DS_Pending == nil) then
		DS_Pending = {};
		DS_NextId = 0;
	end
	DS_NextId = DS_NextId + 1;
	self.Id = DS_NextId;
	self.Active = nil;
	self.Holding = nil;
end

function DS_Conversation:ShutDown()
	if (self.Active ~= nil) then
		self._type.Close(self);
	end
end

function DS_Conversation:Start()
	if (DS_Version == nil) then
		System:Log("DS Conversation: the Dialog System plugin is not installed");
		return;
	end
	if (self.Npc == nil or self.Bank == nil or self.Mission == nil or self.Active ~= nil) then
		return;
	end
	self.Active = 1;
	self.Holding = 1;
	DS_Talking = self.Id;
	DS_Pending[self.Id] = self;
	PushPlayerActionMap("dialogsystem");
	DS_Begin(self.Id, self.Npc);
	LookAtTarget(self.Npc, GetLocalPlayerId());
	DS_Bank(self.Bank);
	local barks = GetFCXBarkManagerService();
	barks:LoadMissionBarkBank(self.Mission);
	barks:RegisterMissionBankLoadedCallback(self.Mission, self.Npc, self, "Event_BankLoaded");
end

function DS_Conversation:Release()
	if (self.Holding ~= nil) then
		self.Holding = nil;
		DS_End();
		PopPlayerActionMap("dialogsystem");
	end
end

function DS_Conversation:End()
	if (self.Active ~= nil) then
		self._type.Close(self);
		return self:Ended();
	end
end

function DS_Conversation:Close()
	self.Active = nil;
	if (DS_Talking == self.Id) then
		DS_Talking = nil;
	end
	DS_Pending[self.Id] = nil;
	self._type.Release(self);
	StopLookatTarget(self.Npc);
	local barks = GetFCXBarkManagerService();
	barks:UnregisterMissionBankLoadedCallback(self.Mission, self.Npc);
	barks:UnloadMissionBarkBank(self.Mission);
end

function DS_Conversation:Event_BankLoaded()
	if (self.Active ~= nil) then
		return self:Started();
	end
end

function DS_Conversation:Event_Interrupted()
	return self._type.End(self);
end

export = DS_Conversation;
DS_Conversation = nil;
