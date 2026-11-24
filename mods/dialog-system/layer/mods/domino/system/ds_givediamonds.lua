-- DOMINO REFLECTION BOX START
--
-- <Display Category="Dialog" Text="DS GiveDiamonds"/>
--
-- <ControlIn  Name="In"/>
-- <DataIn     Name="Count"  Type="Core|int"/>
--
-- <ControlOut Name="Out"/>
-- <Stateless/>
--
-- DOMINO REFLECTION BOX END

-- Diamonds into the player's case, counted up on the HUD as a pickup's are.

DS_GiveDiamonds = {
};

function DS_GiveDiamonds:Create(cbox)
	-- left empty on purpose
end

function DS_GiveDiamonds:Init(cbox)
	-- left empty on purpose
end

function DS_GiveDiamonds:ShutDown()
	-- left empty on purpose
end

function DS_GiveDiamonds:In()
	if (self.Count ~= nil) then
		AddDiamonds(self.Count);
	end
	return self:Out();
end

export = DS_GiveDiamonds;
DS_GiveDiamonds = nil;
