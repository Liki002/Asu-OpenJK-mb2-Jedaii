#ifndef SV_RANKED_DB_H
#define SV_RANKED_DB_H

#include "qcommon/q_shared.h"
#include "server.h"

// Define a maximum string length for user names and IPs, passwords etc.
#define MAX_AUTH_STRING 64

qboolean Ranked_IsValidAuthString(const char *s);
void Ranked_SafeUserKey(const char *username, char *out, int outSize);

// Struct for keeping track of what a player has done in the current
// round/match. This matches the volatile data in gameEventHandler.ts
typedef struct {
  int roundKills;
  int roundEliminations;  // Kills that permanently eliminated someone from round
  int roundDeaths;
  int roundAssists;       // From RENS assistId / ranked_assist command
  int roundObjective;     // Objective completions this round
  int roundLootDrops;     // Objective loot drops this round (cap)
  int roundSpawns;        // Spawns this round (1 = initial, >1 = reinforcements used)
  int roundTeamKills;     // Team kills this round (ranked penalty escalates)
  qboolean roundSurvived; // True if alive at round end
  int latestTeamId; // To identify if they are Red or Blue for match win
  int killStreak;
  int bountyValue;
  int multiKillCount;
  int bombStreak;
  int lastKillTime;   // milliseconds
  int lastActiveTime; // milliseconds

  // Track kills against specific players for domination (1 player -> count)
  // To keep it simple in C++, we just use an array matching MAX_CLIENTS
  int killsOnPlayers[64];

  qboolean loggedIn;
  qboolean isTemp;   // If qtrue, player has not authenticated — stats are in-memory only, not persisted
  qboolean inDuel;
  qboolean isFrozen; // Admin Force Freeze active
  vec3_t frozenOrigin; // Position where player was frozen
  int burnExpireTime; // Timestamp when burn effect ends
  int burnNextDamageTime; // Timestamp for next periodic 5 HP burn damage
  float speedMultiplier; // Movement speed multiplier (e.g. 2.0 = 2x speed)
  int grantedWeaponsMask; // Bitmask of weapons granted during session/round
  int lastGrantedWeapon;  // ID of last granted weapon to enforce active weapon holding
  qboolean godForce;      // Infinite force energy
  int grantedForcePowersMask; // Bitmask of force powers granted
  int grantedForceLevels[18]; // Level per force power (1-3)
  int remainingLives;     // Custom lives count (-1 = off, >=0 = limited lives)
  qboolean livesActive;   // Custom lives system active for player
  qboolean wasDeadLastFrame; // Helper for death detection
  int duelOpponent;
  int duelStartTime; // ms
  int lastBP;        // Last reported Block Points (BP) from client/game
  int minDuelBP;              // Lowest BP reached during current duel
  int guardBreaksInflicted;   // Count of guard breaks landed on opponent during duel
  int guardBreaksSuffered;    // Count of guard breaks suffered (BP=0) during duel
  qboolean guardBroken;       // Whether player is currently in 0 BP guard-break state
  qboolean hadSaberAtStart;   // Whether player held a lightsaber when the duel started
  qboolean hadDisarmInMatch;  // Whether a disarm occurred at any point during this duel (prevents voiding)
  qboolean isCurrentlyDisarmed; // Whether player is currently disarmed (saber knocked away on floor)
  int disarmsInflicted;       // Count of disarms landed on opponent during duel

  
  // Economy / betting state
  int currentBetTarget;
  int currentBetAmount;

  int lastRollTime;   // Last time !roll was used
  int jailExpireTime; // Engine time when probation/jail expires

  int activeXpBoost;    // +50% XP this round
  int activeCrBoost;    // +50% credits this round
  int activeLuckyCharm; // +10% roll luck this round
  int activeEloBoost;   // +15% Elo gain for next duel win

  // Adventure system (per-player)
  int adventureNodeIdx;     // -1 = not on an adventure, else index into sv_rankedAdventureNodes[]
  int adventureCooldownEnd; // svs.time when player can start another adventure

  int pendingPartyLeader; // Client ID of party leader who invited this player (-1 if none)
  int pendingPartyJoinRequester; // Client ID who requested to join this leader's party (-1 if none)

  int tempElo;                    // In-memory session ELO (starts at 1000 for guests, synced on login for registered)
  char username[MAX_AUTH_STRING]; // Used for saving back to DB
  char displayName[MAX_AUTH_STRING]; // Un-truncated display name from auth/client
  qboolean rankedEnabled;         // qtrue = ranked matches enabled, qfalse = casual/unranked
  char lastDuelOpponent[MAX_AUTH_STRING]; // Anti-farm: track last opponent username
  int consecutiveSameOpponentCount;       // Anti-farm: consecutive matches vs same opponent
} rankedMatchState_t;

// Externally accessible match state array (parallel to svs.clients)
extern rankedMatchState_t sv_rankedPlayers[64];

#define MAX_PARTY_MEMBERS 6
typedef struct {
    qboolean active;
    char teamName[64];
    int teamColorIdx; // 0=Blue, 1=Red, 2=Green, 3=Yellow, 4=Purple, 5=Orange, 6=Black, 7=White
    int memberCount;
    int clientNums[MAX_PARTY_MEMBERS];
    int score;
} rankedParty_t;

extern rankedParty_t sv_rankedParties[64];
void SV_Ranked_UpdateParty(int leaderId);



// Core Database Methods
struct cJSON;
struct cJSON *SV_Ranked_GetAccount(const char *username);
struct cJSON *SV_Ranked_GetAccountByGUID(const char *guid);
void SV_Ranked_GenerateRandomUsername(char *out, int size);
void SV_Ranked_GenerateRandomPassword(char *out, int size);
const char *SV_Ranked_GetActiveMode(void);
void SV_Ranked_Init(void);
void SV_Ranked_Shutdown(void);
void SV_Ranked_LoadAccounts(void);
void SV_Ranked_SaveAccounts(void);
void SV_Ranked_Log(const char *fmt, ...);

// Configuration System
void SV_Ranked_LoadConfig(void);
void SV_Ranked_SaveConfig(void);
struct cJSON* SV_Ranked_GetSetting(const char *key);

// User Authentication
void SV_Ranked_LoginOrRegister(client_t *cl, const char *username,
                               const char *password);
void SV_Ranked_Logout(client_t *cl);

// Economy and Progression Additions
void UpdateAccountCredits(const char *username, int credDelta);
const char *SV_Ranked_GetItemDisplayName(const char *key);
int SV_Ranked_CalculateLevel(int xp);
const char* SV_Ranked_GetTitle(int fr, struct cJSON *acc = 0);
// Rank ladder helpers (rank_titles / rank_thresholds in config.json).
// A player keeps the rank they hold (modes.<mode>.rank_idx) until they drop
// rank_demote_buffer (default 25) below its threshold, so ranks do not flip
// back and forth around a threshold.
int SV_Ranked_RankCount(void);
// Central mode: drops accounts that were read from accounts.json at startup
// (before server.cfg enabled central mode) so they can never be logged into.
void SV_Ranked_DropDiskAccountCache(void);
// Usage counters for ranked chat commands (CMD_STATS line in ranked.log).
void SV_Ranked_CountCommand(const char *cmd);
void SV_Ranked_FlushCommandStats(void);
int SV_Ranked_RankIndexForElo(int fr);
int SV_Ranked_RankThreshold(int idx);
int SV_Ranked_RankDemoteBuffer(void);
int SV_Ranked_HeldRankIndex(struct cJSON *modeData, int fr);

// Match Updates
void SV_Ranked_ClientConnect(client_t *cl);
void SV_Ranked_ClientDisconnect(client_t *cl);
void SV_Ranked_AutoRegisterByGUID(client_t *cl);
void SV_Ranked_DB_RecordDuelAnalysis(const char *winnerName, const char *loserName, int winHealth, int winBP, int winEloDelta, int loseEloDelta, int durationSec);
int SV_Ranked_GetPlayerBP(int clientNum);


// Trivia
void SV_Ranked_Trivia_HandleAnswer(client_t *cl, const char *message);

// Adventure
void SV_Ranked_Adventure_Start(client_t *cl);
void SV_Ranked_Adventure_Choose(client_t *cl, int choiceIndex);

// Simple stat display
void SV_Ranked_ShowStats(client_t *cl);
void SV_Ranked_ShowStatsTarget(client_t *cl, const char *targetName);
void SV_Ranked_InspectPlayer(client_t *cl, int targetClientNum);
void SV_Ranked_ShowTop(client_t *cl);
void SV_Ranked_ShowTopAll(client_t *cl);   // all servers (central mode); same as ShowTop otherwise
void SV_Ranked_ShowRank(client_t *cl);
void SV_Ranked_ShowRankThresholds(client_t *cl);
void SV_Ranked_ShowTopCredits(client_t *cl);
void SV_Ranked_ShowTopChat(client_t *cl);
void SV_Ranked_CountChat(client_t *cl, const char *msg);
void SV_Ranked_ShowTopPotato(client_t *cl);
void SV_Ranked_ShowWanted(client_t *cl);
void SV_Ranked_ShowQuests(client_t *cl);
void SV_Ranked_ShowPartyStudio(client_t *cl);
void SV_Ranked_PartyChat(client_t *cl, const char *msg);
rankedParty_t *SV_Ranked_GetPlayerParty(int clientNum, int *outLeaderId);
void SV_Ranked_ShowAchievements(client_t *cl);
void SV_Ranked_SetBounty(client_t *cl, const char *targetName, int amount);
void SV_Ranked_ShowBountyList(client_t *cl);
void SV_Ranked_ShowCredits(client_t *cl);
void SV_Ranked_ShowShop(client_t *cl);
void SV_Ranked_ShopBuy(client_t *cl, const char *itemName);
void SV_Ranked_ShopSell(client_t *cl, const char *itemName);
void SV_Ranked_ShopUse(client_t *cl, const char *itemName);
void SV_Ranked_Cmd_SetWinMsg(client_t *cl, const char *msg);
void SV_Ranked_Cmd_SetWinSnd(client_t *cl, const char *snd);
void SV_Ranked_Cmd_AdminGiveItem(client_t *cl, const char *target, const char *itemKey, int amount);
qboolean SV_Ranked_IsAdmin(client_t *cl);
qboolean SV_Ranked_IsHighAdmin(client_t *cl);
void SV_Ranked_Cmd_AdminGiveGun(client_t *cl, const char *target, const char *gunName);
void SV_Ranked_Cmd_AdminGiveAll(client_t *cl, const char *targetName);
void SV_Ranked_Cmd_AdminFreeze(client_t *cl, const char *target);
void SV_Ranked_Cmd_AdminUnfreeze(client_t *cl, const char *target);
void SV_Ranked_Cmd_Bring(client_t *cl, const char *target);
void SV_Ranked_Cmd_Goto(client_t *cl, const char *target);
void SV_Ranked_Cmd_Burn(client_t *cl, const char *target);
void SV_Ranked_Cmd_Speed(client_t *cl, const char *target, float multiplier);

// Daily Quest System
void SV_Ranked_CheckAndRefreshDailyQuests(const char *username, client_t *cl);
void SV_Ranked_ProgressQuest(const char *username, const char *statKey, int amount, client_t *cl);
void SV_Ranked_ShowQuests(client_t *cl);

// Weapon Name Mapping
const char *SV_Ranked_GetWeaponName(const char *raw);

// Achievement System
void SV_Ranked_GrantAchievement(const char *username, const char *achId, client_t *cl);
void SV_Ranked_CheckKillAchievements(const char *username, int totalKills, int streak, int meleeKills, int bombKills, int dominations, client_t *cl);
void SV_Ranked_CheckDuelAchievements(const char *username, int duelWins, int elo, client_t *cl);
void SV_Ranked_CheckEconomyAchievements(const char *username, client_t *cl);
void SV_Ranked_CheckLevelAchievements(const char *username, int newLevel, client_t *cl);

// Rival System
void SV_Ranked_TrackRival(const char *username, const char *opponentGuid, const char *opponentName);
void SV_Ranked_RecordRecentDuel(const char *username, const char *opponentName, qboolean isWin, int eloChange);

// Shop Pricing overrides
int SV_Ranked_GetShopPrice(const char *itemKey, int defaultPrice);
int SV_Ranked_GetShopSellBack(const char *itemKey, int defaultSellBack);

// Loot drops and collections (FA / Legends)
void SV_Ranked_RollLoot(int killerId, int victimId);
void SV_Ranked_RollLootObjective(int clientNum);
void SV_Ranked_RollLootAssist(int assistId, int victimId);
void SV_Ranked_ShowCollection(client_t *cl);
void SV_Ranked_ScrapDuplicates(client_t *cl, const char *arg);
void SV_Ranked_ProcessObjectiveComplete(int clientNum);
void SV_Ranked_ProcessAssist(int assistId, int victimId);

// Non-blocking Debounced Database Saving
void SV_Ranked_MarkAccountsDirty(void);
void SV_Ranked_SaveAccountsIfDirty(qboolean force);

// Cross-Server Real-time UDP Telemetry
void SV_Ranked_SendTelemetry(const char *jsonPayload);
void SV_Ranked_RecordDuelTelemetry(int winnerId, int loserId, int winEloChange, int loseEloChange,
                                   int wMmr, int lMmr, int durationSecs,
                                   int winHealth, int winArmor, int winForce,
                                   const char *winWeaponStr, const char *winStyleStr,
                                   const char *loseWeaponStr, const char *loseStyleStr);
void SV_Ranked_SendConnectTelemetry(client_t *cl, const char *guid);
void SV_Ranked_SendDisconnectTelemetry(client_t *cl);
void SV_RankedReloadAccounts_f(void);

#endif // SV_RANKED_DB_H
