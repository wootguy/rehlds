#pragma once

#include "engine.h"

class CMoveCommandRateLimiter {
public:
	CMoveCommandRateLimiter();
	void Frame();
	void MoveCommandsIssued(unsigned int clientId, unsigned int numCmds);
	void ClientConnected(unsigned int clientId);

private:
	void UpdateAverageRates(double currentTime);
	void CheckBurstRate(unsigned int clientId);
	void CheckAverageRate(unsigned int clientId);

private:
	float m_AverageMoveCmdRate[MAX_CLIENTS];
	int m_CurrentMoveCmds[MAX_CLIENTS];
	double m_LastCheckTime;
};

extern CMoveCommandRateLimiter g_MoveCommandRateLimiter;

class CStringCommandsRateLimiter {
public:
	CStringCommandsRateLimiter();
	void Frame();
	void StringCommandIssued(unsigned int clientId);
	void ClientConnected(unsigned int clientId);

private:
	void UpdateAverageRates(double currentTime);
	void CheckBurstRate(unsigned int clientId);
	void CheckAverageRate(unsigned int clientId);

private:
	float m_AverageStringCmdRate[MAX_CLIENTS];
	int m_CurrentStringCmds[MAX_CLIENTS];
	double m_LastCheckTime;
};

extern CStringCommandsRateLimiter g_StringCommandsRateLimiter;

class CDlFileRateLimiter {
public:
	CDlFileRateLimiter();
	// Consumes one token for a dlfile request. Returns TRUE when the request
	// must be dropped because the client's bucket is empty.
	qboolean DlFileIssued(unsigned int clientId);
	void ClientConnected(unsigned int clientId);

private:
	float GetBucketCapacity();
	void CheckEmptyStrikes(unsigned int clientId);

private:
	float m_Tokens[MAX_CLIENTS];
	double m_LastRefillTime[MAX_CLIENTS];
	unsigned int m_EmptyStrikes[MAX_CLIENTS];
};

extern CDlFileRateLimiter g_DlFileRateLimiter;

// Limits how much of something each client can send. Unused amounts are saved up, to allow bursts.
class CClientBudget {
public:
	CClientBudget();
	// Returns false if the client sent too much, and what they sent should be ignored
	bool Spend(unsigned int clientId, float amount, float perSecond, float maxSaved);
	void ClientConnected(unsigned int clientId);

private:
	float m_Spent[MAX_CLIENTS];
	double m_LastSpendTime[MAX_CLIENTS];
};

// Like CClientBudget, but for addresses instead of players. Only use it for addresses that can't be forged
// (ones that sent the right challenge), or anyone could use up someone else's.
class CAddressBudget {
public:
	CAddressBudget();
	// Returns false if the address sent too much
	bool Spend(const netadr_t &adr, float amount, float perSecond, float maxSaved);

private:
	struct address_t {
		byte ip[4];
		float spent;
		double lastSpendTime; // 0 = unused
	};
	address_t m_Addresses[256];
};

extern CAddressBudget g_ConnectBudget;

extern CClientBudget g_ResourceListBudget;
extern CClientBudget g_VoiceDataBudget;
extern CClientBudget g_NewConnectionBudget;
extern CClientBudget g_JoiningCommandBudget;
extern CClientBudget g_NewPlayerModelBudget;

extern cvar_t sv_rehlds_voicerate;

class CUserCmdTimeLimiter {
public:
	CUserCmdTimeLimiter();
	void Frame();
	bool CheckLimits(unsigned int clientId, usercmd_t *ucmd);
	void ClientConnected(unsigned int clientId);

private:

	double TimeDifference(uint64_t start, uint64_t end) const;

	enum TimeAbuseType {
		ABUSE_NONE = -1,
		ABUSE_SPEEDHACK,
		ABUSE_SLOWMO,
		ABUSE_MAX
	};

	struct usercmd_state_t {
		// limits state
		unsigned int ticksThisFrame;
		unsigned int consecutiveNullCmds;

		// time drift state
		uint64_t msecTime;
		uint64_t joinTime;
		uint64_t lastUpdateTime;
		double avgMsec;
		double avgServerTime;
		double accMsecStable;
		uint64_t numFrames;
		unsigned int lastTickTime;
		unsigned int warnings[ABUSE_MAX];
	};

	usercmd_state_t m_States[MAX_CLIENTS];
};

extern CUserCmdTimeLimiter g_UserCmdTimeLimiter;

extern void Rehlds_Security_Init();
extern void Rehlds_Security_Shutdown();
extern void Rehlds_Security_Frame();
extern void Rehlds_Security_ClientConnected(unsigned int clientId);
