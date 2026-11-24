-- DOMINO REFLECTION BOX START
--
-- <Display Category="Dialog" Text="DS Say"/>
--
-- <ControlIn  Name="In"/>
-- <DataIn     Name="Npc"       Type="Nomad|entity"/>
-- <DataIn     Name="Mission"   Type="Core|string"/>
-- <DataIn     Name="Line"      Type="Core|string"/>
-- <DataIn     Name="Continue"  Type="Core|bool"/>
--
-- <ControlOut Name="Finished"  Delayed="true"/>
--
-- DOMINO REFLECTION BOX END

-- One voiced line from the conversation's bank, by its tag. With Continue, the use hand comes up on
-- the NPC after the line and Finished waits for it.

DS_Say = {
};

function DS_Say:Create(cbox)
	-- left empty on purpose
end

function DS_Say:Init(cbox)
	self.callidFinished = nil;
	self.callidUse = nil;
end

function DS_Say:ShutDown()
	self._type.RemoveCallbacks(self);
end

function DS_Say:RemoveCallbacks()
	local callbacks = CScriptCallbackSystem_GetInstance();
	if (self.callidFinished ~= nil) then
		callbacks:RemoveCallback(self.Npc, self.callidFinished);
		self.callidFinished = nil;
	end
	if (self.callidUse ~= nil) then
		callbacks:RemoveCallback(self.Npc, self.callidUse);
		self.callidUse = nil;
		CDominoManager_GetInstance():SendCommandEventToEntity(self.Npc, "SetUsability", "false", 1);
	end
end

function DS_Say:In()
	if (DS_Talking == nil or self.Npc == nil or self.Mission == nil or self.Line == nil) then
		return;
	end
	self._type.RemoveCallbacks(self);
	self.callidFinished = CScriptCallbackSystem_GetInstance():RegisterEventCallback(self.Npc, self, "Event_Finished", "PlayBarkFinished");
	CDominoManager_GetInstance():SendCommandEventToEntity2(self.Npc, "PlayBark", self, "Event_Sent", self.Mission, self.Line, GetInvalidEntityId());
end

function DS_Say:Event_Sent()
end

function DS_Say:Event_Finished()
	self._type.RemoveCallbacks(self);
	if (DS_Talking == nil) then
		return;
	end
	if (self.Continue == 1) then
		self.callidUse = CScriptCallbackSystem_GetInstance():RegisterEventCallback(self.Npc, self, "Event_Use", "Use");
		CDominoManager_GetInstance():SendCommandEventToEntity(self.Npc, "SetUsability", "true", 1);
		return;
	end
	return self:Finished();
end

function DS_Say:Event_Use()
	self._type.RemoveCallbacks(self);
	if (DS_Talking ~= nil) then
		return self:Finished();
	end
end

export = DS_Say;
DS_Say = nil;
