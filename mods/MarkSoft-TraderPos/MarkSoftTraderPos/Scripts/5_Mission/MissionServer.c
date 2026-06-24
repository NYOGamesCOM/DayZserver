class TraderPosPending
{
	string Hub;
	string Trader;
	ref array<float> Position;
	ref array<float> Orientation;
};

modded class MissionServer
{
	protected void TraderPos_EnsureDirs()
	{
		MakeDirectory("$profile:MarkSoftRP");
		MakeDirectory("$profile:MarkSoftRP/trader-pos-pending");
	}

	override void OnInit()
	{
		super.OnInit();
		TraderPos_EnsureDirs();
	}

	protected bool TraderPos_IsAdmin(string steamId)
	{
		if (steamId == "")
		{
			return false;
		}

		FileHandle fh = OpenFile("$profile:VPPAdminTools/Permissions/SuperAdmins/SuperAdmins.txt", FileMode.READ);
		if (!fh)
		{
			return false;
		}

		string line;
		while (FGets(fh, line) >= 0)
		{
			line.Trim();
			if (line == steamId)
			{
				CloseFile(fh);
				return true;
			}
		}

		CloseFile(fh);
		return false;
	}

	protected string TraderPos_ResolveHub(string key)
	{
		key.ToLower();

		if (key == "gm" || key == "green" || key == "greenmountain" || key == "green_mountain")
		{
			return "Green Mountain";
		}
		if (key == "krasno" || key == "krasnostav")
		{
			return "Krasnostav";
		}
		if (key == "berezino")
		{
			return "Berezino";
		}
		if (key == "nwaf")
		{
			return "NWAF";
		}
		if (key == "electro" || key == "elektro" || key == "elektrozavodsk")
		{
			return "Elektrozavodsk";
		}
		if (key == "stary" || key == "starysobor")
		{
			return "Stary Sobor";
		}

		return "";
	}

	protected string TraderPos_ResolveTrader(string key)
	{
		key.ToLower();

		if (key == "atm")
		{
			return "ATM";
		}
		if (key == "marie" || key == "kevin" || key == "bob" || key == "john" || key == "pablo")
		{
			string first = key.Substring(0, 1);
			first.ToUpper();
			return first + key.Substring(1, key.Length() - 1);
		}

		return "";
	}

	protected PlayerBase TraderPos_FindPlayerByIdentityId(string identityId)
	{
		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);

		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase pb = PlayerBase.Cast(players.Get(i));
			if (!pb || !pb.GetIdentity())
			{
				continue;
			}
			if (pb.GetIdentity().GetId() == identityId)
			{
				return pb;
			}
		}

		return null;
	}

	protected void TraderPos_Notify(PlayerBase player, string text)
	{
		if (player)
		{
			player.MessageStatus(text);
		}
	}

	protected void TraderPos_Save(PlayerBase player, string hubKey, string traderKey)
	{
		string hub = TraderPos_ResolveHub(hubKey);
		string trader = TraderPos_ResolveTrader(traderKey);

		if (hub == "" || trader == "")
		{
			TraderPos_Notify(player, "TraderPos: unknown hub or trader. Chat: !trader help");
			return;
		}

		vector pos = player.GetPosition();
		vector ori = player.GetOrientation();

		TraderPosPending pending = new TraderPosPending();
		pending.Hub = hub;
		pending.Trader = trader;
		pending.Position = {pos[0], pos[1], pos[2]};
		pending.Orientation = {ori[0], ori[1], ori[2]};

		string fileKey = hub;
		fileKey.Replace(" ", "_");
		string path = "$profile:MarkSoftRP/trader-pos-pending/" + fileKey + "_" + trader + ".json";

		JsonFileLoader<TraderPosPending>.JsonSaveFile(path, pending);

		string msg = "TraderPos saved " + hub + " / " + trader + ". Run apply-trader-tweaks.ps1 then restart server.";
		TraderPos_Notify(player, msg);
		GetGame().AdminLog("[TraderPos] " + player.GetIdentity().GetPlainId() + " saved " + hub + "/" + trader + " @ " + pos.ToString());
	}

	protected void TraderPos_HandleChat(PlayerBase player, string message)
	{
		if (!player || !player.GetIdentity())
		{
			return;
		}

		message.Trim();
		if (message.Length() < 8)
		{
			return;
		}

		string lower = message;
		lower.ToLower();
		if (lower.IndexOf("!trader") != 0)
		{
			return;
		}

		if (!TraderPos_IsAdmin(player.GetIdentity().GetPlainId()))
		{
			TraderPos_Notify(player, "TraderPos: VPP super-admin only.");
			return;
		}

		if (lower == "!trader help" || lower == "!trader")
		{
			TraderPos_Notify(player, "Stand + face NPC direction, then: !trader save <hub> <trader>");
			TraderPos_Notify(player, "Hubs: gm krasno berezino nwaf electro stary");
			TraderPos_Notify(player, "Traders: marie kevin bob john pablo atm");
			return;
		}

		if (lower.IndexOf("!trader save ") != 0)
		{
			TraderPos_Notify(player, "TraderPos: use !trader save <hub> <trader>");
			return;
		}

		string args = message.Substring(13, message.Length() - 13);
		args.Trim();

		TStringArray parts = new TStringArray;
		args.Split(" ", parts);
		if (parts.Count() < 2)
		{
			TraderPos_Notify(player, "TraderPos: !trader save <hub> <trader>");
			return;
		}

		TraderPos_Save(player, parts.Get(0), parts.Get(1));
	}

	override void OnEvent(EventType eventTypeId, Param params)
	{
		if (eventTypeId == ChatMessageEventTypeID)
		{
			ChatMessageEventParams chatParams = ChatMessageEventParams.Cast(params);
			if (chatParams)
			{
				PlayerBase sender = TraderPos_FindPlayerByIdentityId(chatParams.param6);
				if (sender)
				{
					TraderPos_HandleChat(sender, chatParams.param3);
				}
			}
		}

		super.OnEvent(eventTypeId, params);
	}
}
