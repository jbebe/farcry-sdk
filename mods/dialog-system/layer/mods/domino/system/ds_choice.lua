-- DOMINO REFLECTION BOX START
--
-- <Display Category="Dialog" Text="DS Choice"/>
--
-- <ControlIn  Name="In"/>
-- <DataIn     Name="Text1"    Type="Core|string"/>
-- <DataIn     Name="Text2"    Type="Core|string"/>
-- <DataIn     Name="Text3"    Type="Core|string"/>
-- <DataIn     Name="Text4"    Type="Core|string"/>
-- <DataIn     Name="Text5"    Type="Core|string"/>
-- <DataIn     Name="Text6"    Type="Core|string"/>
--
-- <ControlOut Name="Choice1"  Delayed="true"/>
-- <ControlOut Name="Choice2"  Delayed="true"/>
-- <ControlOut Name="Choice3"  Delayed="true"/>
-- <ControlOut Name="Choice4"  Delayed="true"/>
-- <ControlOut Name="Choice5"  Delayed="true"/>
-- <ControlOut Name="Choice6"  Delayed="true"/>
--
-- DOMINO REFLECTION BOX END

-- The player's answers, each a string-table key, shown as a list in the running conversation; the
-- row picked fires its Choice pin. Rows end at the first empty Text.

DS_Choice = {
};

function DS_Choice:Create(cbox)
	-- left empty on purpose
end

function DS_Choice:Init(cbox)
	if (DS_Pending == nil) then
		DS_Pending = {};
		DS_NextId = 0;
	end
	DS_NextId = DS_NextId + 1;
	self.Id = DS_NextId;
end

function DS_Choice:ShutDown()
	DS_Pending[self.Id] = nil;
end

function DS_Choice:In()
	if (DS_Talking == nil or self.Text1 == nil) then
		return;
	end
	DS_Pending[self.Id] = self;
	DS_Choose(self.Id, self.Text1, self.Text2, self.Text3, self.Text4, self.Text5, self.Text6);
end

function DS_Choice:Event_Picked(row)
	DS_Pending[self.Id] = nil;
	if (DS_Talking == nil) then
		return;
	end
	if (row == 1) then
		return self:Choice1();
	elseif (row == 2) then
		return self:Choice2();
	elseif (row == 3) then
		return self:Choice3();
	elseif (row == 4) then
		return self:Choice4();
	elseif (row == 5) then
		return self:Choice5();
	elseif (row == 6) then
		return self:Choice6();
	end
end

export = DS_Choice;
DS_Choice = nil;
