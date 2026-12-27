/* ============================================================================
   MU Online Season 22 Part 1-1 (IGC Server Suite)
   05_CharacterDB_Procs_S22.sql - Stored Procedures Season 22 (CharacterDB)
   Aplicar em: [MuOnline] e [BattleCore]
   Total de procedures neste arquivo: 118
   Target: SQL Server 2012+ (idempotente)
   ============================================================================ */

SET NOCOUNT ON;
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleAllJoinUserSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleAllJoinUserSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleAllJoinUserSelect]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT G_Name, G_Number AS [Number], CharName FROM dbo.IGC_ARCA_BATTLE_MEMBER;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleAllMarkCntSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleAllMarkCntSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleAllMarkCntSelect]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT G_Name, MarkCnt FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG ORDER BY MarkCnt DESC, RegDate ASC;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleGuildInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleGuildInsert];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleGuildInsert]
    @GuildName  VARCHAR(128) = NULL,
    @MasterName VARCHAR(128) = NULL,
    @GuildNum   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    -- answers of the GameServer: 0 registered, 3 six guilds already, 4 this guild already (1 would be "not the guild master")
    IF EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_GUILD WHERE G_Number = @GuildNum)
    BEGIN
        SELECT CAST(4 AS INT) AS Result;
        RETURN;
    END
    IF (SELECT COUNT(1) FROM dbo.IGC_ARCA_BATTLE_GUILD) >= 6
    BEGIN
        SELECT CAST(3 AS INT) AS Result;
        RETURN;
    END
    INSERT INTO dbo.IGC_ARCA_BATTLE_GUILD (G_Number, G_Name, MasterName, MemberCount, ObeliskIndex)
    VALUES (@GuildNum, LEFT(ISNULL(@GuildName, ''), 8), LEFT(ISNULL(@MasterName, ''), 10), 1, 0);
    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE CharName = @MasterName)
        INSERT INTO dbo.IGC_ARCA_BATTLE_MEMBER (G_Name, G_Number, CharName)
        VALUES (LEFT(ISNULL(@GuildName, ''), 8), @GuildNum, LEFT(ISNULL(@MasterName, ''), 10));
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleGuildMarkInfoAllDel', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleGuildMarkInfoAllDel];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleGuildMarkInfoAllDel]
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleGuildMemberInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleGuildMemberInsert];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleGuildMemberInsert]
    @GuildName VARCHAR(128) = NULL,
    @CharName  VARCHAR(128) = NULL,
    @GuildNum  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    -- answers of the GameServer: 0 registered, 7 the guild is not registered, 8 this character already
    IF EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE CharName = @CharName)
    BEGIN
        SELECT CAST(8 AS INT) AS Result;
        RETURN;
    END
    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_GUILD WHERE G_Number = @GuildNum)
    BEGIN
        SELECT CAST(7 AS INT) AS Result;
        RETURN;
    END
    INSERT INTO dbo.IGC_ARCA_BATTLE_MEMBER (G_Name, G_Number, CharName)
    VALUES (LEFT(ISNULL(@GuildName, ''), 8), @GuildNum, LEFT(ISNULL(@CharName, ''), 10));
    UPDATE dbo.IGC_ARCA_BATTLE_GUILD
    SET MemberCount = (SELECT COUNT(1) FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE G_Number = @GuildNum)
    WHERE G_Number = @GuildNum;
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleGuildMemberSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleGuildMemberSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleGuildMemberSelect]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT(1) AS Result FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE G_Number = @GuildNum;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleGuildNamesSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleGuildNamesSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleGuildNamesSelect]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT G_Name FROM dbo.IGC_ARCA_BATTLE_GUILD;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleInfoDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleInfoDelete];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleInfoDelete]
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_ARCA_BATTLE_WIN_GUILD;
    DELETE FROM dbo.IGC_ARCA_BATTLE_MEMBER;
    DELETE FROM dbo.IGC_ARCA_BATTLE_GUILD;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMarkCntSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMarkCntSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMarkCntSelect]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    -- -1 = "more than 250 guilds registered" (answer 17 of the GameServer); a guild without marks has 0 and may register
    IF EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG WHERE G_Number = @GuildNum)
        SELECT MarkCnt AS Result FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG WHERE G_Number = @GuildNum;
    ELSE IF (SELECT COUNT(1) FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG) >= 250
        SELECT CAST(-1 AS INT) AS Result;
    ELSE
        SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMarkInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMarkInsert];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMarkInsert]
    @GuildName   VARCHAR(128) = NULL,
    @GuildNum    INT = 0,
    @GuildMaster VARCHAR(128) = NULL,
    @MarkCnt     BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG WHERE G_Number = @GuildNum)
        UPDATE dbo.IGC_ARCA_BATTLE_GUILDMARK_REG
        SET G_Name = LEFT(ISNULL(@GuildName, ''), 8),
            G_Master = LEFT(ISNULL(@GuildMaster, ''), 10),
            MarkCnt = MarkCnt + CAST(ISNULL(@MarkCnt, 0) AS INT),
            RegDate = GETDATE()
        WHERE G_Number = @GuildNum;
    ELSE
        INSERT INTO dbo.IGC_ARCA_BATTLE_GUILDMARK_REG (G_Number, G_Name, G_Master, MarkCnt, RegDate)
        VALUES (@GuildNum, LEFT(ISNULL(@GuildName, ''), 8), LEFT(ISNULL(@GuildMaster, ''), 10), CAST(ISNULL(@MarkCnt, 0) AS INT), GETDATE());
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMarkRankSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMarkRankSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMarkRankSelect]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Rank INT = 0, @MarkCnt INT = 0;
    ;WITH Ranked AS (
        SELECT G_Number, MarkCnt, ROW_NUMBER() OVER (ORDER BY MarkCnt DESC, RegDate ASC) AS Rn
        FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG
    )
    SELECT @Rank = CAST(Rn AS INT), @MarkCnt = MarkCnt FROM Ranked WHERE G_Number = @GuildNum;
    SELECT ISNULL(@Rank, 0) AS [Rank], ISNULL(@MarkCnt, 0) AS [MarkCnt];
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMarkRegDel', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMarkRegDel];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMarkRegDel]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG WHERE G_Number = @GuildNum;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMemberSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMemberSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMemberSelect]
    @CharName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE CharName = @CharName)
        SELECT CAST(0 AS INT) AS Result;
    ELSE
        SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMemberUnderSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMemberUnderSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMemberUnderSelect]
    @GuildName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT(1) AS Result FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE G_Name = @GuildName;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMinGuildDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMinGuildDelete];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMinGuildDelete]
    @GuildName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE G_Name = @GuildName;
    DELETE FROM dbo.IGC_ARCA_BATTLE_GUILD WHERE G_Name = @GuildName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleMinGuildSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleMinGuildSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleMinGuildSelect]
    @GuildName      VARCHAR(128) = NULL,
    @MinGuildMemNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Cnt INT = 0;
    SELECT @Cnt = COUNT(1) FROM dbo.IGC_ARCA_BATTLE_MEMBER WHERE G_Name = @GuildName;
    IF @Cnt < ISNULL(@MinGuildMemNum, 0)
        SELECT CAST(-1 AS INT) AS Result;
    ELSE
        SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleProcInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleProcInsert];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleProcInsert]
    @ProcState INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_ARCA_BATTLE_PROC;
    INSERT INTO dbo.IGC_ARCA_BATTLE_PROC (ProcState, UpdatedAt) VALUES (ISNULL(@ProcState, 0), GETDATE());
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleProcSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleProcSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleProcSelect]
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @State INT = 0;
    SELECT TOP 1 @State = ProcState FROM dbo.IGC_ARCA_BATTLE_PROC ORDER BY UpdatedAt DESC;
    SELECT ISNULL(@State, 0) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleTopRankSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleTopRankSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleTopRankSelect]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 6 G_Name, MarkCnt FROM dbo.IGC_ARCA_BATTLE_GUILDMARK_REG ORDER BY MarkCnt DESC, RegDate ASC;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleWinGuildInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleWinGuildInsert];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleWinGuildInsert]
    @GuildName     VARCHAR(128) = NULL,
    @GuildNum      INT = 0,
    @OccupyObelisk INT = 0,
    @ObeliskGroup  INT = 0,
    @Dummy         BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_WIN_GUILD WHERE ObeliskGroup = @ObeliskGroup)
        UPDATE dbo.IGC_ARCA_BATTLE_WIN_GUILD
        SET G_Number = ISNULL(@GuildNum, 0), G_Name = LEFT(ISNULL(@GuildName, ''), 8), OuccupyObelisk = ISNULL(@OccupyObelisk, 0), WinDate = GETDATE()
        WHERE ObeliskGroup = @ObeliskGroup;
    ELSE
        INSERT INTO dbo.IGC_ARCA_BATTLE_WIN_GUILD (ObeliskGroup, G_Number, G_Name, OuccupyObelisk, WinDate)
        VALUES (ISNULL(@ObeliskGroup, 0), ISNULL(@GuildNum, 0), LEFT(ISNULL(@GuildName, ''), 8), ISNULL(@OccupyObelisk, 0), GETDATE());
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArcaBattleWinGuildSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArcaBattleWinGuildSelect];
GO
CREATE PROCEDURE dbo.[IGC_ArcaBattleWinGuildSelect]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT G_Name, G_Number, OuccupyObelisk, ObeliskGroup
    FROM dbo.IGC_ARCA_BATTLE_WIN_GUILD;
END
GO

IF OBJECT_ID(N'dbo.IGC_ArtifactUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ArtifactUpdate];
GO
CREATE PROCEDURE dbo.[IGC_ArtifactUpdate]
    @Name          VARCHAR(128) = NULL,
    @Position      INT = 0,
    @Serial        BIGINT = 0,
    @RI            INT = 0,
    @ArtifactLevel INT = 0,
    @ArtifactType  INT = 0,
    @Option1Index  INT = 0, @Option1Value INT = 0,
    @Option2Index  INT = 0, @Option2Value INT = 0,
    @Option3Index  INT = 0, @Option3Value INT = 0,
    @InventoryType INT = 0,
    @Page          INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ArtifactInfo WHERE Name = @Name AND Serial = @Serial)
        UPDATE dbo.IGC_ArtifactInfo
        SET Position = ISNULL(@Position, 0), ArtifactLevel = ISNULL(@ArtifactLevel, 0), ArtifactType = ISNULL(@ArtifactType, 0),
            Option1Index = ISNULL(@Option1Index, 0), Option1Value = ISNULL(@Option1Value, 0),
            Option2Index = ISNULL(@Option2Index, 0), Option2Value = ISNULL(@Option2Value, 0),
            Option3Index = ISNULL(@Option3Index, 0), Option3Value = ISNULL(@Option3Value, 0),
            InventoryType = ISNULL(@InventoryType, 0), Page = ISNULL(@Page, 0)
        WHERE Name = @Name AND Serial = @Serial;
    ELSE
        INSERT INTO dbo.IGC_ArtifactInfo (Name, Serial, Position, ArtifactLevel, ArtifactType, Option1Index, Option1Value, Option2Index, Option2Value, Option3Index, Option3Value, InventoryType, Page)
        VALUES (@Name, ISNULL(@Serial, 0), ISNULL(@Position, 0), ISNULL(@ArtifactLevel, 0), ISNULL(@ArtifactType, 0), ISNULL(@Option1Index, 0), ISNULL(@Option1Value, 0), ISNULL(@Option2Index, 0), ISNULL(@Option2Value, 0), ISNULL(@Option3Index, 0), ISNULL(@Option3Value, 0), ISNULL(@InventoryType, 0), ISNULL(@Page, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBoxAddUser', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BlessingBoxAddUser];
GO
CREATE PROCEDURE dbo.[IGC_BlessingBoxAddUser]
    @Name         VARCHAR(128) = NULL,
    @SkillGetType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BlessingBox_Character WHERE Name = @Name)
        UPDATE dbo.IGC_BlessingBox_Character SET SkillGetType = ISNULL(@SkillGetType, 0), AcquireDate = GETDATE() WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_BlessingBox_Character (Name, SpreadCount, SkillGetType, AcquireDate, AddedAt)
        VALUES (@Name, 0, ISNULL(@SkillGetType, 0), GETDATE(), GETDATE());
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBoxGetUser', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BlessingBoxGetUser];
GO
CREATE PROCEDURE dbo.[IGC_BlessingBoxGetUser]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Name, SpreadCount, SkillGetType FROM dbo.IGC_BlessingBox_Character WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBoxIncSpread', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BlessingBoxIncSpread];
GO
CREATE PROCEDURE dbo.[IGC_BlessingBoxIncSpread]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_BlessingBox_Character SET SpreadCount = SpreadCount + 1 WHERE Name = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBoxLoadRegen', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BlessingBoxLoadRegen];
GO
CREATE PROCEDURE dbo.[IGC_BlessingBoxLoadRegen]
    @Id INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Regen INT = 0;
    SELECT @Regen = RegenMonster FROM dbo.IGC_BlessingBox_Regen WHERE Id = @Id;
    SELECT ISNULL(@Regen, 0) AS RegenMonster;
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBoxSaveRegen', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BlessingBoxSaveRegen];
GO
CREATE PROCEDURE dbo.[IGC_BlessingBoxSaveRegen]
    @Id           INT = 0,
    @RegenMonster INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BlessingBox_Regen WHERE Id = @Id)
        UPDATE dbo.IGC_BlessingBox_Regen SET RegenMonster = ISNULL(@RegenMonster, 0) WHERE Id = @Id;
    ELSE
        INSERT INTO dbo.IGC_BlessingBox_Regen (Id, RegenMonster) VALUES (@Id, ISNULL(@RegenMonster, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_GetPermission', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ChaosCastleFinal_GetPermission];
GO
CREATE PROCEDURE dbo.[IGC_ChaosCastleFinal_GetPermission]
    @Name    VARCHAR(128) = NULL,
    @CCFType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ChaosCastleFinal_Ranking WHERE Name = @Name)
       OR NOT EXISTS (SELECT 1 FROM dbo.IGC_ChaosCastleFinal_Ranking)
        SELECT CAST(0 AS INT) AS Result;
    ELSE
        SELECT CAST(-1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_GetRank', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ChaosCastleFinal_GetRank];
GO
CREATE PROCEDURE dbo.[IGC_ChaosCastleFinal_GetRank]
    @CCFType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 50
        CAST(ROW_NUMBER() OVER (ORDER BY Point DESC, CharLevel DESC, CharExp DESC) AS INT) AS mRank,
        Name AS mName,
        Point AS mPoint
    FROM dbo.IGC_ChaosCastleFinal_Scores
    WHERE CCFType = @CCFType
    ORDER BY Point DESC, CharLevel DESC, CharExp DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_Renew', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ChaosCastleFinal_Renew];
GO
CREATE PROCEDURE dbo.[IGC_ChaosCastleFinal_Renew]
    @CCFType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_ChaosCastleFinal_Ranking;
    INSERT INTO dbo.IGC_ChaosCastleFinal_Ranking (Name, AccountID, Point, [Rank])
    SELECT TOP 50 s.Name, ISNULL(c.AccountID, ''), s.Point,
           ROW_NUMBER() OVER (ORDER BY s.Point DESC, s.CharLevel DESC, s.CharExp DESC)
    FROM dbo.IGC_ChaosCastleFinal_Scores s
    LEFT JOIN dbo.Character c ON c.Name = s.Name
    WHERE s.CCFType = @CCFType
    ORDER BY s.Point DESC, s.CharLevel DESC, s.CharExp DESC;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_Save', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ChaosCastleFinal_Save];
GO
CREATE PROCEDURE dbo.[IGC_ChaosCastleFinal_Save]
    @Name      VARCHAR(128) = NULL,
    @Point     INT = 0,
    @CharClass INT = 0,
    @CharLevel INT = 0,
    @CharExp   BIGINT = 0,
    @CCFType   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ChaosCastleFinal_Scores WHERE Name = @Name AND CCFType = @CCFType)
        UPDATE dbo.IGC_ChaosCastleFinal_Scores
        SET Point = Point + ISNULL(@Point, 0), CharClass = ISNULL(@CharClass, 0), CharLevel = ISNULL(@CharLevel, 0), CharExp = ISNULL(@CharExp, 0)
        WHERE Name = @Name AND CCFType = @CCFType;
    ELSE
        INSERT INTO dbo.IGC_ChaosCastleFinal_Scores (Name, CCFType, CharClass, CharLevel, CharExp, Point, [Rank])
        VALUES (@Name, ISNULL(@CCFType, 0), ISNULL(@CharClass, 0), ISNULL(@CharLevel, 0), ISNULL(@CharExp, 0), ISNULL(@Point, 0), 0);
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_CharacterItemDropLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CharacterItemDropLoad];
GO
CREATE PROCEDURE dbo.[IGC_CharacterItemDropLoad]
    @CharacterID INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT item_drop_id, item_drop_count
    FROM dbo.IGC_CharacterItemDrop
    WHERE CharacterID = @CharacterID;
END
GO

IF OBJECT_ID(N'dbo.IGC_CharacterItemDropReset', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CharacterItemDropReset];
GO
CREATE PROCEDURE dbo.[IGC_CharacterItemDropReset]
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_CharacterItemDrop;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_CharacterItemDropSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CharacterItemDropSave];
GO
CREATE PROCEDURE dbo.[IGC_CharacterItemDropSave]
    @CharacterID INT = 0,
    @DropID      INT = 0,
    @DropCount   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_CharacterItemDrop WHERE CharacterID = @CharacterID AND item_drop_id = @DropID)
        UPDATE dbo.IGC_CharacterItemDrop SET item_drop_count = ISNULL(@DropCount, 0) WHERE CharacterID = @CharacterID AND item_drop_id = @DropID;
    ELSE
        INSERT INTO dbo.IGC_CharacterItemDrop (CharacterID, item_drop_id, item_drop_count) VALUES (@CharacterID, @DropID, ISNULL(@DropCount, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ClassQuest_MonsterKillLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ClassQuest_MonsterKillLoad];
GO
CREATE PROCEDURE dbo.[IGC_ClassQuest_MonsterKillLoad]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT QuestIndex,
           MonsterIndex_1, MonsterKillCount_1,
           MonsterIndex_2, MonsterKillCount_2,
           MonsterIndex_3, MonsterKillCount_3,
           MonsterIndex_4, MonsterKillCount_4,
           MonsterIndex_5, MonsterKillCount_5
    FROM dbo.IGC_ClassQuest_MonsterKill
    WHERE CharacterName = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_ClassQuest_MonsterKillSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ClassQuest_MonsterKillSave];
GO
CREATE PROCEDURE dbo.[IGC_ClassQuest_MonsterKillSave]
    @Name   VARCHAR(128) = NULL,
    @Quest  INT = 0,
    @MI1    INT = 0, @MC1 INT = 0,
    @MI2    INT = 0, @MC2 INT = 0,
    @MI3    INT = 0, @MC3 INT = 0,
    @MI4    INT = 0, @MC4 INT = 0,
    @MI5    INT = 0, @MC5 INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ClassQuest_MonsterKill WHERE CharacterName = @Name)
        UPDATE dbo.IGC_ClassQuest_MonsterKill
        SET QuestIndex = ISNULL(@Quest, 0),
            MonsterIndex_1 = ISNULL(@MI1, 0), MonsterKillCount_1 = ISNULL(@MC1, 0),
            MonsterIndex_2 = ISNULL(@MI2, 0), MonsterKillCount_2 = ISNULL(@MC2, 0),
            MonsterIndex_3 = ISNULL(@MI3, 0), MonsterKillCount_3 = ISNULL(@MC3, 0),
            MonsterIndex_4 = ISNULL(@MI4, 0), MonsterKillCount_4 = ISNULL(@MC4, 0),
            MonsterIndex_5 = ISNULL(@MI5, 0), MonsterKillCount_5 = ISNULL(@MC5, 0)
        WHERE CharacterName = @Name;
    ELSE
        INSERT INTO dbo.IGC_ClassQuest_MonsterKill (CharacterName, QuestIndex, MonsterIndex_1, MonsterKillCount_1, MonsterIndex_2, MonsterKillCount_2, MonsterIndex_3, MonsterKillCount_3, MonsterIndex_4, MonsterKillCount_4, MonsterIndex_5, MonsterKillCount_5)
        VALUES (@Name, ISNULL(@Quest, 0), ISNULL(@MI1, 0), ISNULL(@MC1, 0), ISNULL(@MI2, 0), ISNULL(@MC2, 0), ISNULL(@MI3, 0), ISNULL(@MC3, 0), ISNULL(@MI4, 0), ISNULL(@MC4, 0), ISNULL(@MI5, 0), ISNULL(@MC5, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DailyRewardCheckCharLevel', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DailyRewardCheckCharLevel];
GO
CREATE PROCEDURE dbo.[IGC_DailyRewardCheckCharLevel]
    @AccountID VARCHAR(128) = NULL,
    @CharLevel INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.Character WHERE AccountID = @AccountID AND (cLevel + mLevel) >= ISNULL(@CharLevel, 0))
        SELECT CAST(1 AS INT) AS Result;
    ELSE
        SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_DevilSquareFinal_CanPartyEnter', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DevilSquareFinal_CanPartyEnter];
GO
CREATE PROCEDURE dbo.[IGC_DevilSquareFinal_CanPartyEnter]
    @AccountID1 VARCHAR(128) = NULL,
    @UserName1  VARCHAR(128) = NULL,
    @AccountID2 VARCHAR(128) = NULL,
    @UserName2  VARCHAR(128) = NULL,
    @DSFType    INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Cnt INT = 0;
    SELECT @Cnt = ISNULL(MAX(EnterCnt), 0)
    FROM dbo.IGC_DevilSquareFinal_Ranking
    WHERE DSFType = @DSFType
      AND ((UserName1 = @UserName1 AND UserName2 = @UserName2) OR (UserName1 = @UserName2 AND UserName2 = @UserName1));
    SELECT CAST(0 AS INT) AS Result, @Cnt AS EnterCount;
END
GO

IF OBJECT_ID(N'dbo.IGC_DevilSquareFinal_GetRank', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DevilSquareFinal_GetRank];
GO
CREATE PROCEDURE dbo.[IGC_DevilSquareFinal_GetRank]
    @DSFType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 50
        CAST(ROW_NUMBER() OVER (ORDER BY Point DESC) AS INT) AS mRank,
        UserName1 AS mUserName1,
        UserName2 AS mUserName2,
        ServerCode1 AS mServerCode1,
        ServerCode2 AS mServerCode2,
        Point AS mPoint,
        mYear, mMonth, mDay
    FROM dbo.IGC_DevilSquareFinal_Ranking
    WHERE DSFType = @DSFType
    ORDER BY Point DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_DevilSquareFinal_Renew', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DevilSquareFinal_Renew];
GO
CREATE PROCEDURE dbo.[IGC_DevilSquareFinal_Renew]
    @DSFType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    ;WITH Ranked AS (
        SELECT Id, ROW_NUMBER() OVER (ORDER BY Point DESC) AS Rn
        FROM dbo.IGC_DevilSquareFinal_Ranking
        WHERE DSFType = @DSFType
    )
    UPDATE r SET [Rank] = CAST(rk.Rn AS INT)
    FROM dbo.IGC_DevilSquareFinal_Ranking r
    INNER JOIN Ranked rk ON rk.Id = r.Id;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DevilSquareFinal_Save', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DevilSquareFinal_Save];
GO
CREATE PROCEDURE dbo.[IGC_DevilSquareFinal_Save]
    @AccountID1 VARCHAR(128) = NULL,
    @UserName1  VARCHAR(128) = NULL,
    @UserLevel1 INT = 0,
    @AccountID2 VARCHAR(128) = NULL,
    @UserName2  VARCHAR(128) = NULL,
    @UserLevel2 INT = 0,
    @Point      INT = 0,
    @DSFType    INT = 0,
    @EnterCnt   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_DevilSquareFinal_Ranking WHERE DSFType = @DSFType AND UserName1 = @UserName1 AND UserName2 = @UserName2)
        UPDATE dbo.IGC_DevilSquareFinal_Ranking
        SET UserLevel1 = ISNULL(@UserLevel1, 0), UserLevel2 = ISNULL(@UserLevel2, 0),
            Point = Point + ISNULL(@Point, 0), EnterCnt = ISNULL(@EnterCnt, EnterCnt + 1),
            mYear = YEAR(GETDATE()), mMonth = MONTH(GETDATE()), mDay = DAY(GETDATE())
        WHERE DSFType = @DSFType AND UserName1 = @UserName1 AND UserName2 = @UserName2;
    ELSE
        INSERT INTO dbo.IGC_DevilSquareFinal_Ranking (AccountID1, UserName1, UserLevel1, ServerCode1, AccountID2, UserName2, UserLevel2, ServerCode2, Point, DSFType, EnterCnt, [Rank], mYear, mMonth, mDay)
        VALUES (LEFT(ISNULL(@AccountID1, ''), 10), LEFT(ISNULL(@UserName1, ''), 10), ISNULL(@UserLevel1, 0), 0, LEFT(ISNULL(@AccountID2, ''), 10), LEFT(ISNULL(@UserName2, ''), 10), ISNULL(@UserLevel2, 0), 0, ISNULL(@Point, 0), ISNULL(@DSFType, 0), ISNULL(@EnterCnt, 1), 0, YEAR(GETDATE()), MONTH(GETDATE()), DAY(GETDATE()));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_EventMapEnterCount_Get', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_EventMapEnterCount_Get];
GO
CREATE PROCEDURE dbo.[IGC_EventMapEnterCount_Get]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_EventMapEnterLimit WHERE Name = @Name)
        INSERT INTO dbo.IGC_EventMapEnterLimit (Name) VALUES (@Name);
    SELECT BloodCastle, ChaosCastle, DevilSquare, DoppelGanger, ImperialGuardian, IllusionTempleRenewal, BossBattle, Labyrinth
    FROM dbo.IGC_EventMapEnterLimit
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_EventMapEnterCount_Set', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_EventMapEnterCount_Set];
GO
CREATE PROCEDURE dbo.[IGC_EventMapEnterCount_Set]
    @Name                  VARCHAR(128) = NULL,
    @BloodCastle           INT = 0,
    @ChaosCastle           INT = 0,
    @DevilSquare           INT = 0,
    @DoppelGanger          INT = 0,
    @ImperialGuardian      INT = 0,
    @IllusionTempleRenewal INT = 0,
    @BossBattle            INT = 0,
    @Labyrinth             INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_EventMapEnterLimit WHERE Name = @Name)
        UPDATE dbo.IGC_EventMapEnterLimit
        SET BloodCastle = ISNULL(@BloodCastle, 0), ChaosCastle = ISNULL(@ChaosCastle, 0),
            DevilSquare = ISNULL(@DevilSquare, 0), DoppelGanger = ISNULL(@DoppelGanger, 0),
            ImperialGuardian = ISNULL(@ImperialGuardian, 0), IllusionTempleRenewal = ISNULL(@IllusionTempleRenewal, 0),
            BossBattle = ISNULL(@BossBattle, 0), Labyrinth = ISNULL(@Labyrinth, 0)
        WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_EventMapEnterLimit (Name, BloodCastle, ChaosCastle, DevilSquare, DoppelGanger, ImperialGuardian, IllusionTempleRenewal, BossBattle, Labyrinth)
        VALUES (@Name, ISNULL(@BloodCastle, 0), ISNULL(@ChaosCastle, 0), ISNULL(@DevilSquare, 0), ISNULL(@DoppelGanger, 0), ISNULL(@ImperialGuardian, 0), ISNULL(@IllusionTempleRenewal, 0), ISNULL(@BossBattle, 0), ISNULL(@Labyrinth, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_EvolutionMonsterInfoLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_EvolutionMonsterInfoLoad];
GO
CREATE PROCEDURE dbo.[IGC_EvolutionMonsterInfoLoad]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT MonsterIndex1, MonsterLevel1, KillCount1,
           MonsterIndex2, MonsterLevel2, KillCount2,
           MonsterIndex3, MonsterLevel3, KillCount3,
           MonsterIndex4, MonsterLevel4, KillCount4,
           MonsterIndex5, MonsterLevel5, KillCount5,
           AccumDmg
    FROM dbo.IGC_EvolutionMonsterInfo
    WHERE AccountID = @AccountID AND Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_EvolutionMonsterInfoSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_EvolutionMonsterInfoSave];
GO
CREATE PROCEDURE dbo.[IGC_EvolutionMonsterInfoSave]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @MI1 INT = 65535, @ML1 INT = 0, @KC1 INT = 0,
    @MI2 INT = 65535, @ML2 INT = 0, @KC2 INT = 0,
    @MI3 INT = 65535, @ML3 INT = 0, @KC3 INT = 0,
    @MI4 INT = 65535, @ML4 INT = 0, @KC4 INT = 0,
    @MI5 INT = 65535, @ML5 INT = 0, @KC5 INT = 0,
    @AccumDmg BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_EvolutionMonsterInfo WHERE Name = @Name)
        UPDATE dbo.IGC_EvolutionMonsterInfo
        SET AccountID = LEFT(ISNULL(@AccountID, ''), 10),
            MonsterIndex1 = ISNULL(@MI1, 65535), MonsterLevel1 = ISNULL(@ML1, 0), KillCount1 = ISNULL(@KC1, 0),
            MonsterIndex2 = ISNULL(@MI2, 65535), MonsterLevel2 = ISNULL(@ML2, 0), KillCount2 = ISNULL(@KC2, 0),
            MonsterIndex3 = ISNULL(@MI3, 65535), MonsterLevel3 = ISNULL(@ML3, 0), KillCount3 = ISNULL(@KC3, 0),
            MonsterIndex4 = ISNULL(@MI4, 65535), MonsterLevel4 = ISNULL(@ML4, 0), KillCount4 = ISNULL(@KC4, 0),
            MonsterIndex5 = ISNULL(@MI5, 65535), MonsterLevel5 = ISNULL(@ML5, 0), KillCount5 = ISNULL(@KC5, 0),
            AccumDmg = ISNULL(@AccumDmg, 0)
        WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_EvolutionMonsterInfo (AccountID, Name, MonsterIndex1, MonsterLevel1, KillCount1, MonsterIndex2, MonsterLevel2, KillCount2, MonsterIndex3, MonsterLevel3, KillCount3, MonsterIndex4, MonsterLevel4, KillCount4, MonsterIndex5, MonsterLevel5, KillCount5, AccumDmg)
        VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@MI1, 65535), ISNULL(@ML1, 0), ISNULL(@KC1, 0), ISNULL(@MI2, 65535), ISNULL(@ML2, 0), ISNULL(@KC2, 0), ISNULL(@MI3, 65535), ISNULL(@ML3, 0), ISNULL(@KC3, 0), ISNULL(@MI4, 65535), ISNULL(@ML4, 0), ISNULL(@KC4, 0), ISNULL(@MI5, 65535), ISNULL(@ML5, 0), ISNULL(@KC5, 0), ISNULL(@AccumDmg, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetLoadRestoreInventory', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetLoadRestoreInventory];
GO
CREATE PROCEDURE dbo.[IGC_GetLoadRestoreInventory]
    @AccountID VARCHAR(10) = NULL,
    @Name      VARCHAR(10) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Empty VARBINARY(MAX) = CAST(REPLICATE(CAST(0xFF AS VARBINARY(MAX)), 230) AS VARBINARY(MAX));

    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_RestoreInventory WHERE Name = @Name)
    BEGIN
        INSERT INTO dbo.IGC_RestoreInventory (Name, Inventory)
        VALUES (@Name, @Empty);
    END
    ELSE IF EXISTS (SELECT 1 FROM dbo.IGC_RestoreInventory WHERE Name = @Name AND (Inventory IS NULL OR DATALENGTH(Inventory) <> 230))
    BEGIN
        UPDATE dbo.IGC_RestoreInventory
        SET Inventory = @Empty
        WHERE Name = @Name;
    END

    SELECT Inventory AS Data
    FROM dbo.IGC_RestoreInventory
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_Get_ManualPlayServer_PlayTime', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_Get_ManualPlayServer_PlayTime];
GO
CREATE PROCEDURE dbo.[IGC_Get_ManualPlayServer_PlayTime]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Value1, Value2 FROM dbo.IGC_ManualPlay_PlayTime WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordDelete];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordDelete]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @MapIndex  INT = 0,
    @mYear     INT = 0,
    @mMonth    INT = 0,
    @mDay      INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_HuntingRecord
    WHERE AccountID = @AccountID AND Name = @Name AND MapIndex = @MapIndex AND mYear = @mYear AND mMonth = @mMonth AND mDay = @mDay;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordDeleteMapAll', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordDeleteMapAll];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordDeleteMapAll]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @MapIndex  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_HuntingRecord
    WHERE AccountID = @AccountID AND Name = @Name AND MapIndex = @MapIndex;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordInfoSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordInfoSave];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordInfoSave]
    @AccountID                VARCHAR(128) = NULL,
    @Name                     VARCHAR(128) = NULL,
    @MapIndex                 INT = 0,
    @mYear                    INT = 0,
    @mMonth                   INT = 0,
    @mDay                     INT = 0,
    @CurrentLevel             INT = 0,
    @HuntingAccrueSecond      INT = 0,
    @NormalAccrueDamage       BIGINT = 0,
    @PentagramAccrueDamage    BIGINT = 0,
    @HealAccrueValue          INT = 0,
    @MonsterKillCount         INT = 0,
    @AccrueExp                BIGINT = 0,
    @BaseExp                  BIGINT = 0,
    @BonusExp                 BIGINT = 0,
    @Class                    INT = 0,
    @MaxNormalDamage          INT = 0,
    @MinNormalDamage          INT = 0,
    @MaxPentagramDamage       INT = 0,
    @MinPentagramDamage       INT = 0,
    @GetNormalAccrueDamage    INT = 0,
    @GetPentagramAccrueDamage INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_HuntingRecord WHERE AccountID = @AccountID AND Name = @Name AND MapIndex = @MapIndex AND mYear = @mYear AND mMonth = @mMonth AND mDay = @mDay)
        UPDATE dbo.IGC_HuntingRecord
        SET CurrentLevel = ISNULL(@CurrentLevel, 0),
            HuntingAccrueSecond = ISNULL(@HuntingAccrueSecond, 0),
            NormalAccrueDamage = ISNULL(@NormalAccrueDamage, 0),
            PentagramAccrueDamage = ISNULL(@PentagramAccrueDamage, 0),
            HealAccrueValue = ISNULL(@HealAccrueValue, 0),
            MonsterKillCount = ISNULL(@MonsterKillCount, 0),
            AccrueExp = ISNULL(@AccrueExp, 0),
            BaseExp = ISNULL(@BaseExp, 0),
            BonusExp = ISNULL(@BonusExp, 0),
            [Class] = ISNULL(@Class, 0),
            MaxNormalDamage = ISNULL(@MaxNormalDamage, 0),
            MinNormalDamage = ISNULL(@MinNormalDamage, 0),
            MaxPentagramDamage = ISNULL(@MaxPentagramDamage, 0),
            MinPentagramDamage = ISNULL(@MinPentagramDamage, 0),
            GetNormalAccrueDamage = ISNULL(@GetNormalAccrueDamage, 0),
            GetPentagramAccrueDamage = ISNULL(@GetPentagramAccrueDamage, 0)
        WHERE AccountID = @AccountID AND Name = @Name AND MapIndex = @MapIndex AND mYear = @mYear AND mMonth = @mMonth AND mDay = @mDay;
    ELSE
        INSERT INTO dbo.IGC_HuntingRecord (AccountID, Name, MapIndex, mYear, mMonth, mDay, CurrentLevel, HuntingAccrueSecond, NormalAccrueDamage, PentagramAccrueDamage, HealAccrueValue, MonsterKillCount, AccrueExp, BaseExp, BonusExp, [Class], MaxNormalDamage, MinNormalDamage, MaxPentagramDamage, MinPentagramDamage, GetNormalAccrueDamage, GetPentagramAccrueDamage)
        VALUES (@AccountID, @Name, ISNULL(@MapIndex, 0), ISNULL(@mYear, 0), ISNULL(@mMonth, 0), ISNULL(@mDay, 0), ISNULL(@CurrentLevel, 0), ISNULL(@HuntingAccrueSecond, 0), ISNULL(@NormalAccrueDamage, 0), ISNULL(@PentagramAccrueDamage, 0), ISNULL(@HealAccrueValue, 0), ISNULL(@MonsterKillCount, 0), ISNULL(@AccrueExp, 0), ISNULL(@BaseExp, 0), ISNULL(@BonusExp, 0), ISNULL(@Class, 0), ISNULL(@MaxNormalDamage, 0), ISNULL(@MinNormalDamage, 0), ISNULL(@MaxPentagramDamage, 0), ISNULL(@MinPentagramDamage, 0), ISNULL(@GetNormalAccrueDamage, 0), ISNULL(@GetPentagramAccrueDamage, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordInfoUserOpenLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordInfoUserOpenLoad];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordInfoUserOpenLoad]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Open INT = 0;
    SELECT @Open = UserOpen FROM dbo.IGC_HuntingRecord_UserOpen WHERE AccountID = @AccountID AND Name = @Name;
    SELECT ISNULL(@Open, 0) AS [UserOpen];
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordInfoUserOpenSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordInfoUserOpenSave];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordInfoUserOpenSave]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @UserOpen  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_HuntingRecord_UserOpen WHERE AccountID = @AccountID AND Name = @Name)
        UPDATE dbo.IGC_HuntingRecord_UserOpen SET UserOpen = ISNULL(@UserOpen, 0) WHERE AccountID = @AccountID AND Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_HuntingRecord_UserOpen (AccountID, Name, UserOpen) VALUES (@AccountID, @Name, ISNULL(@UserOpen, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordLoad];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordLoad]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @MapIndex  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 200
        MapIndex, mYear, mMonth, mDay, CurrentLevel, HuntingAccrueSecond,
        NormalAccrueDamage, PentagramAccrueDamage, HealAccrueValue, MonsterKillCount,
        AccrueExp, BaseExp, BonusExp, [Class],
        MaxNormalDamage, MinNormalDamage, MaxPentagramDamage, MinPentagramDamage,
        GetNormalAccrueDamage, GetPentagramAccrueDamage
    FROM dbo.IGC_HuntingRecord
    WHERE AccountID = @AccountID AND Name = @Name AND MapIndex = @MapIndex
    ORDER BY mYear DESC, mMonth DESC, mDay DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecordLoad_Current', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_HuntingRecordLoad_Current];
GO
CREATE PROCEDURE dbo.[IGC_HuntingRecordLoad_Current]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @MapIndex  INT = 0,
    @Year      INT = 0,
    @Month     INT = 0,
    @Day       INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT
        MapIndex, mYear, mMonth, mDay, CurrentLevel, HuntingAccrueSecond,
        NormalAccrueDamage, PentagramAccrueDamage, HealAccrueValue, MonsterKillCount,
        AccrueExp, BaseExp, BonusExp, [Class],
        MaxNormalDamage, MinNormalDamage, MaxPentagramDamage, MinPentagramDamage,
        GetNormalAccrueDamage, GetPentagramAccrueDamage
    FROM dbo.IGC_HuntingRecord
    WHERE AccountID = @AccountID AND Name = @Name AND MapIndex = @MapIndex AND mYear = @Year AND mMonth = @Month AND mDay = @Day;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GetGuildCnt', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_GetGuildCnt];
GO
CREATE PROCEDURE dbo.[IGC_ITL_GetGuildCnt]
    @GuildName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ISNULL(SUM(EnterCount), 0) AS mEnterCount
    FROM dbo.IGC_ITL_GuildRank
    WHERE GuildName = @GuildName;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GetGuildRank', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_GetGuildRank];
GO
CREATE PROCEDURE dbo.[IGC_ITL_GetGuildRank]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 56
        CAST(ROW_NUMBER() OVER (ORDER BY Point DESC, Win DESC, OccupiedCount DESC) AS INT) AS mRank,
        GuildName AS mGuildName,
        Win AS mWin,
        Lose AS mLose
    FROM dbo.IGC_ITL_GuildRank
    ORDER BY Point DESC, Win DESC, OccupiedCount DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GetTournament', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_GetTournament];
GO
CREATE PROCEDURE dbo.[IGC_ITL_GetTournament]
    @ITLType INT = 2
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 6
        CAST(ROW_NUMBER() OVER (ORDER BY Point DESC, Win DESC, OccupiedCount DESC) AS INT) AS mRank,
        GuildName AS mGuildName,
        ITLType AS mITLType,
        Win AS mWin,
        Lose AS mLose
    FROM dbo.IGC_ITL_GuildRank
    WHERE ITLType = @ITLType
    ORDER BY Point DESC, Win DESC, OccupiedCount DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GetUserEnterCnt', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_GetUserEnterCnt];
GO
CREATE PROCEDURE dbo.[IGC_ITL_GetUserEnterCnt]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ISNULL(SUM(EnterCount), 0) AS mEnterCount
    FROM dbo.IGC_ITL_UserRank
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GetUserRewardList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_GetUserRewardList];
GO
CREATE PROCEDURE dbo.[IGC_ITL_GetUserRewardList]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 6
        CAST(ROW_NUMBER() OVER (ORDER BY Win DESC, KillPoint DESC, OccupiedCount DESC) AS INT) AS mRank,
        Name AS mUserName,
        GuildName AS mGuildName,
        EnterCount AS mEnterCount,
        KillPoint AS mPoint,
        CAST(RewardFlag AS INT) AS mGotReward
    FROM dbo.IGC_ITL_UserRank
    ORDER BY Win DESC, KillPoint DESC, OccupiedCount DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GiveReward', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_GiveReward];
GO
CREATE PROCEDURE dbo.[IGC_ITL_GiveReward]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_ITL_UserRank SET RewardFlag = 1 WHERE Name = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_RenewGuildRank', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_RenewGuildRank];
GO
CREATE PROCEDURE dbo.[IGC_ITL_RenewGuildRank]
    @ITLType INT = 1
AS
BEGIN
    SET NOCOUNT ON;
    ;WITH Ranked AS (
        SELECT GuildName, ITLType, ROW_NUMBER() OVER (ORDER BY Point DESC, Win DESC, OccupiedCount DESC) AS Rn
        FROM dbo.IGC_ITL_GuildRank
        WHERE ITLType = @ITLType
    )
    UPDATE g SET [Rank] = CAST(r.Rn AS INT)
    FROM dbo.IGC_ITL_GuildRank g
    INNER JOIN Ranked r ON r.GuildName = g.GuildName AND r.ITLType = g.ITLType;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_UpdateGuildPoint', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_UpdateGuildPoint];
GO
CREATE PROCEDURE dbo.[IGC_ITL_UpdateGuildPoint]
    @GuildName     VARCHAR(128) = NULL,
    @ITLType       INT = 0,
    @Win           INT = 0,
    @Lose          INT = 0,
    @OccupiedCount INT = 0,
    @EnterCount    INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Pts INT = ISNULL(@Win, 0) * 3 + ISNULL(@OccupiedCount, 0);
    IF EXISTS (SELECT 1 FROM dbo.IGC_ITL_GuildRank WHERE GuildName = @GuildName AND ITLType = @ITLType)
        UPDATE dbo.IGC_ITL_GuildRank
        SET Win = Win + ISNULL(@Win, 0),
            Lose = Lose + ISNULL(@Lose, 0),
            OccupiedCount = OccupiedCount + ISNULL(@OccupiedCount, 0),
            EnterCount = EnterCount + ISNULL(@EnterCount, 0),
            Point = Point + @Pts
        WHERE GuildName = @GuildName AND ITLType = @ITLType;
    ELSE
        INSERT INTO dbo.IGC_ITL_GuildRank (GuildName, ITLType, Win, Lose, OccupiedCount, EnterCount, Point, [Rank])
        VALUES (LEFT(ISNULL(@GuildName, ''), 8), ISNULL(@ITLType, 0), ISNULL(@Win, 0), ISNULL(@Lose, 0), ISNULL(@OccupiedCount, 0), ISNULL(@EnterCount, 0), @Pts, 0);
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_UpdateUserPoint', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_UpdateUserPoint];
GO
CREATE PROCEDURE dbo.[IGC_ITL_UpdateUserPoint]
    @Name              VARCHAR(128) = NULL,
    @GuildName         VARCHAR(128) = NULL,
    @ITLType           INT = 0,
    @OccupiedCount     INT = 0,
    @KillPoint         INT = 0,
    @InvalidationCount INT = 0,
    @EnterCount        INT = 0,
    @Win               INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ITL_UserRank WHERE Name = @Name AND ITLType = @ITLType)
        UPDATE dbo.IGC_ITL_UserRank
        SET GuildName = LEFT(ISNULL(@GuildName, ''), 8),
            OccupiedCount = OccupiedCount + ISNULL(@OccupiedCount, 0),
            KillPoint = KillPoint + ISNULL(@KillPoint, 0),
            InvalidationCount = InvalidationCount + ISNULL(@InvalidationCount, 0),
            EnterCount = EnterCount + ISNULL(@EnterCount, 0),
            Win = Win + ISNULL(@Win, 0)
        WHERE Name = @Name AND ITLType = @ITLType;
    ELSE
        INSERT INTO dbo.IGC_ITL_UserRank (Name, GuildName, ITLType, OccupiedCount, KillPoint, InvalidationCount, EnterCount, Win, RewardFlag)
        VALUES (LEFT(ISNULL(@Name, ''), 10), LEFT(ISNULL(@GuildName, ''), 8), ISNULL(@ITLType, 0), ISNULL(@OccupiedCount, 0), ISNULL(@KillPoint, 0), ISNULL(@InvalidationCount, 0), ISNULL(@EnterCount, 0), ISNULL(@Win, 0), 0);
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_UserRewardRenew', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ITL_UserRewardRenew];
GO
CREATE PROCEDURE dbo.[IGC_ITL_UserRewardRenew]
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_ITL_UserRank SET RewardFlag = 0;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_LabyrinthLeagueLogSetSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LabyrinthLeagueLogSetSave];
GO
CREATE PROCEDURE dbo.[IGC_LabyrinthLeagueLogSetSave]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Floor     INT = 0,
    @Score     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.IGC_LabyrinthLeagueLog (AccountID, Name, GroupLevel, GroupNum, Floor, Score, LogDate)
    VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), 0, 0, ISNULL(@Floor, 0), ISNULL(@Score, 0), GETDATE());
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_LabyrinthLeagueSavePoint', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LabyrinthLeagueSavePoint];
GO
CREATE PROCEDURE dbo.[IGC_LabyrinthLeagueSavePoint]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @TodayClear INT = 0,
    @Point      BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_LabyrinthLeagueUser WHERE Name = @Name)
        UPDATE dbo.IGC_LabyrinthLeagueUser
        SET AccountID = LEFT(ISNULL(@AccountID, ''), 10),
            TodayClear = ISNULL(@TodayClear, 0),
            LeaguePoint = CAST(ISNULL(@Point, 0) AS INT)
        WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_LabyrinthLeagueUser (AccountID, Name, [Class], GroupLevel, GroupNum, LeaguePoint, TodayClear)
        VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), 0, 0, 0, CAST(ISNULL(@Point, 0) AS INT), ISNULL(@TodayClear, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_Labyrinth_GetTopLevelGroup', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_Labyrinth_GetTopLevelGroup];
GO
CREATE PROCEDURE dbo.[IGC_Labyrinth_GetTopLevelGroup]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ISNULL(MAX(GroupLevel), 0) AS TopLevelGroup FROM dbo.IGC_LabyrinthLeagueUser;
END
GO

IF OBJECT_ID(N'dbo.IGC_Labyrinth_LeagueAddUser', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_Labyrinth_LeagueAddUser];
GO
CREATE PROCEDURE dbo.[IGC_Labyrinth_LeagueAddUser]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @Class      INT = 0,
    @GroupLevel INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @NextGroup INT = ISNULL((SELECT MAX(GroupNum) FROM dbo.IGC_LabyrinthLeagueUser WHERE GroupLevel = @GroupLevel), 0);
    IF (SELECT COUNT(1) FROM dbo.IGC_LabyrinthLeagueUser WHERE GroupLevel = @GroupLevel AND GroupNum = @NextGroup) >= 5
        SET @NextGroup = @NextGroup + 1;

    IF EXISTS (SELECT 1 FROM dbo.IGC_LabyrinthLeagueUser WHERE Name = @Name)
        UPDATE dbo.IGC_LabyrinthLeagueUser
        SET AccountID = LEFT(ISNULL(@AccountID, ''), 10), [Class] = ISNULL(@Class, 0), GroupLevel = ISNULL(@GroupLevel, 0), GroupNum = @NextGroup
        WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_LabyrinthLeagueUser (AccountID, Name, [Class], GroupLevel, GroupNum, LeaguePoint, TodayClear)
        VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@Class, 0), ISNULL(@GroupLevel, 0), @NextGroup, 0, 0);
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_Labyrinth_LoadUserInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_Labyrinth_LoadUserInfo];
GO
CREATE PROCEDURE dbo.[IGC_Labyrinth_LoadUserInfo]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_LabyrinthLeagueUser WHERE AccountID = @AccountID AND Name = @Name)
        SELECT CAST(0 AS INT) AS Result, LeaguePoint AS Point, TodayClear
        FROM dbo.IGC_LabyrinthLeagueUser
        WHERE AccountID = @AccountID AND Name = @Name;
    ELSE
        SELECT CAST(1 AS INT) AS Result, CAST(0 AS INT) AS Point, CAST(0 AS INT) AS TodayClear;
END
GO

IF OBJECT_ID(N'dbo.IGC_Labyrinth_LoadUserLeagueData', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_Labyrinth_LoadUserLeagueData];
GO
CREATE PROCEDURE dbo.[IGC_Labyrinth_LoadUserLeagueData]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Param     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @GL INT = NULL, @GN INT = NULL;
    SELECT @GL = GroupLevel, @GN = GroupNum FROM dbo.IGC_LabyrinthLeagueUser WHERE AccountID = @AccountID AND Name = @Name;
    IF @GL IS NULL
        RETURN 0;
    SELECT [Class], LeaguePoint AS Point, Name, GroupNum, GroupLevel
    FROM dbo.IGC_LabyrinthLeagueUser
    WHERE GroupLevel = @GL AND GroupNum = @GN;
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadAutoStat', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadAutoStat];
GO
CREATE PROCEDURE dbo.[IGC_LoadAutoStat]
    @CharacterId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT enabled, percentage, stop_at_target, free_points_min,
           strength_val, dexterity_val, vitality_val, energy_val, command_val,
           strength_target, dexterity_target, vitality_target, energy_target, command_target
    FROM dbo.IGC_AutoStat
    WHERE CharacterId = @CharacterId;
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadGuideQuestInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadGuideQuestInfo];
GO
CREATE PROCEDURE dbo.[IGC_LoadGuideQuestInfo]
    @CharacterId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT quest_id, [count], [state], [date] FROM dbo.IGC_GuideQuestInfo WHERE CharacterId = @CharacterId;
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadItemBankInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadItemBankInfo];
GO
CREATE PROCEDURE dbo.[IGC_LoadItemBankInfo]
    @CharacterID INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT bank_type, bank_level, cur_item_count
    FROM dbo.IGC_ItemBank
    WHERE CharacterID = @CharacterID;
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadMonsterKillCountData', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadMonsterKillCountData];
GO
CREATE PROCEDURE dbo.[IGC_LoadMonsterKillCountData]
    @CharacterId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT monster_id, kill_count FROM dbo.IGC_MonsterKillCount WHERE CharacterId = @CharacterId;
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadMuQuestInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadMuQuestInfo];
GO
CREATE PROCEDURE dbo.[IGC_LoadMuQuestInfo]
    @CharacterId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT quest_id, [state], objective, [date] FROM dbo.IGC_MuQuestInfo WHERE CharacterId = @CharacterId;
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulConverterGainInfoSet', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MonsterSoulConverterGainInfoSet];
GO
CREATE PROCEDURE dbo.[IGC_MonsterSoulConverterGainInfoSet]
    @Name       VARCHAR(128) = NULL,
    @ItemCode   INT = 0,
    @SerialCode BIGINT = 0,
    @ItemStatus INT = 0,
    @GainType1  INT = -1, @GainCount1 INT = 0,
    @GainType2  INT = -1, @GainCount2 INT = 0,
    @GainType3  INT = -1, @GainCount3 INT = 0,
    @GainType4  INT = -1, @GainCount4 INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_MonsterSoulConverter
    SET ItemStatus = ISNULL(@ItemStatus, 0),
        GainType1 = ISNULL(@GainType1, -1), GainCount1 = ISNULL(@GainCount1, 0),
        GainType2 = ISNULL(@GainType2, -1), GainCount2 = ISNULL(@GainCount2, 0),
        GainType3 = ISNULL(@GainType3, -1), GainCount3 = ISNULL(@GainCount3, 0),
        GainType4 = ISNULL(@GainType4, -1), GainCount4 = ISNULL(@GainCount4, 0)
    WHERE Name = @Name AND ItemCode = @ItemCode AND SerialCode = @SerialCode;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulConverterInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MonsterSoulConverterInsert];
GO
CREATE PROCEDURE dbo.[IGC_MonsterSoulConverterInsert]
    @Name              VARCHAR(128) = NULL,
    @ItemCode          INT = 0,
    @ItemStatus        INT = 0,
    @SerialCode        BIGINT = 0,
    @LeftDate          INT = 0,
    @ExpireDateConvert BIGINT = 0,
    @ConverterLevel    INT = 0,
    @GainType1         INT = -1, @GainCount1 INT = 0,
    @GainType2         INT = -1, @GainCount2 INT = 0,
    @GainType3         INT = -1, @GainCount3 INT = 0,
    @GainType4         INT = -1, @GainCount4 INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MonsterSoulConverter WHERE Name = @Name AND ItemCode = @ItemCode AND SerialCode = @SerialCode)
        UPDATE dbo.IGC_MonsterSoulConverter
        SET ItemStatus = ISNULL(@ItemStatus, 0), LeftDate = ISNULL(@LeftDate, 0), ExpireDateConvert = ISNULL(@ExpireDateConvert, 0), ConverterLevel = ISNULL(@ConverterLevel, 0),
            GainType1 = ISNULL(@GainType1, -1), GainCount1 = ISNULL(@GainCount1, 0),
            GainType2 = ISNULL(@GainType2, -1), GainCount2 = ISNULL(@GainCount2, 0),
            GainType3 = ISNULL(@GainType3, -1), GainCount3 = ISNULL(@GainCount3, 0),
            GainType4 = ISNULL(@GainType4, -1), GainCount4 = ISNULL(@GainCount4, 0)
        WHERE Name = @Name AND ItemCode = @ItemCode AND SerialCode = @SerialCode;
    ELSE
        INSERT INTO dbo.IGC_MonsterSoulConverter (Name, ItemCode, ItemStatus, SerialCode, ConverterLevel, LeftDate, ExpireDateConvert, GainType1, GainCount1, GainType2, GainCount2, GainType3, GainCount3, GainType4, GainCount4)
        VALUES (@Name, ISNULL(@ItemCode, 0), ISNULL(@ItemStatus, 0), ISNULL(@SerialCode, 0), ISNULL(@ConverterLevel, 0), ISNULL(@LeftDate, 0), ISNULL(@ExpireDateConvert, 0), ISNULL(@GainType1, -1), ISNULL(@GainCount1, 0), ISNULL(@GainType2, -1), ISNULL(@GainCount2, 0), ISNULL(@GainType3, -1), ISNULL(@GainCount3, 0), ISNULL(@GainType4, -1), ISNULL(@GainCount4, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulConverterSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MonsterSoulConverterSelect];
GO
CREATE PROCEDURE dbo.[IGC_MonsterSoulConverterSelect]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ItemCode, ItemStatus, SerialCode, ConverterLevel, ExpireDateConvert,
           GainType1, GainCount1, GainType2, GainCount2, GainType3, GainCount3, GainType4, GainCount4
    FROM dbo.IGC_MonsterSoulConverter
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulConverterUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MonsterSoulConverterUpdate];
GO
CREATE PROCEDURE dbo.[IGC_MonsterSoulConverterUpdate]
    @Name       VARCHAR(128) = NULL,
    @ItemCode   INT = 0,
    @SerialCode BIGINT = 0,
    @ItemStatus INT = 0,
    @Value      INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF @Value = 1
        DELETE FROM dbo.IGC_MonsterSoulConverter WHERE Name = @Name AND ItemCode = @ItemCode AND SerialCode = @SerialCode;
    ELSE
        UPDATE dbo.IGC_MonsterSoulConverter SET ItemStatus = ISNULL(@ItemStatus, 0) WHERE Name = @Name AND ItemCode = @ItemCode AND SerialCode = @SerialCode;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulPurchasesSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MonsterSoulPurchasesSelect];
GO
CREATE PROCEDURE dbo.[IGC_MonsterSoulPurchasesSelect]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_MonsterSoul_ItemBuyLimit WHERE Name = @Name)
        SELECT CAST(0 AS INT) AS [AvailablePurchases];
    ELSE
        SELECT AvailablePurchases FROM dbo.IGC_MonsterSoul_ItemBuyLimit WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulPurchasesUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MonsterSoulPurchasesUpdate];
GO
CREATE PROCEDURE dbo.[IGC_MonsterSoulPurchasesUpdate]
    @Name               VARCHAR(128) = NULL,
    @AvailablePurchases INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MonsterSoul_ItemBuyLimit WHERE Name = @Name)
        UPDATE dbo.IGC_MonsterSoul_ItemBuyLimit SET AvailablePurchases = ISNULL(@AvailablePurchases, 0) WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_MonsterSoul_ItemBuyLimit (Name, AvailablePurchases) VALUES (@Name, ISNULL(@AvailablePurchases, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MuunConditionInfoDel', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MuunConditionInfoDel];
GO
CREATE PROCEDURE dbo.[IGC_MuunConditionInfoDel]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_Muun_ConditionInfo WHERE Name = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MuunConditionInfoGetLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MuunConditionInfoGetLoad];
GO
CREATE PROCEDURE dbo.[IGC_MuunConditionInfoGetLoad]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT SlotIndex, ConditionType, [Value]
    FROM dbo.IGC_Muun_ConditionInfo
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_MuunConditionInfoSetSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MuunConditionInfoSetSave];
GO
CREATE PROCEDURE dbo.[IGC_MuunConditionInfoSetSave]
    @Name          VARCHAR(128) = NULL,
    @SlotIndex     INT = 0,
    @ConditionType INT = 0,
    @Value         INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_Muun_ConditionInfo WHERE Name = @Name AND SlotIndex = @SlotIndex)
        UPDATE dbo.IGC_Muun_ConditionInfo SET ConditionType = ISNULL(@ConditionType, 0), [Value] = ISNULL(@Value, 0)
        WHERE Name = @Name AND SlotIndex = @SlotIndex;
    ELSE
        INSERT INTO dbo.IGC_Muun_ConditionInfo (Name, SlotIndex, ConditionType, [Value])
        VALUES (@Name, ISNULL(@SlotIndex, 0), ISNULL(@ConditionType, 0), ISNULL(@Value, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MuunPeriodInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MuunPeriodInsert];
GO
CREATE PROCEDURE dbo.[IGC_MuunPeriodInsert]
    @Name       VARCHAR(128) = NULL,
    @ItemType   INT = 0,
    @Serial     BIGINT = 0,
    @Duration   INT = 0,
    @ExpireDate BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_Muun_Period WHERE Name = @Name AND ItemType = @ItemType AND Serial = @Serial)
        UPDATE dbo.IGC_Muun_Period
        SET Duration = ISNULL(@Duration, 0), ExpireDateConvert = ISNULL(@ExpireDate, 0), UsedInfo = 1
        WHERE Name = @Name AND ItemType = @ItemType AND Serial = @Serial;
    ELSE
        INSERT INTO dbo.IGC_Muun_Period (Name, ItemType, Serial, Duration, ExpireDateConvert, UsedInfo)
        VALUES (@Name, ISNULL(@ItemType, 0), ISNULL(@Serial, 0), ISNULL(@Duration, 0), ISNULL(@ExpireDate, 0), 1);
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_MuunPeriodSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MuunPeriodSelect];
GO
CREATE PROCEDURE dbo.[IGC_MuunPeriodSelect]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ItemType, Serial, ExpireDateConvert
    FROM dbo.IGC_Muun_Period
    WHERE Name = @Name AND UsedInfo = 1;
END
GO

IF OBJECT_ID(N'dbo.IGC_MuunPeriodUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MuunPeriodUpdate];
GO
CREATE PROCEDURE dbo.[IGC_MuunPeriodUpdate]
    @Name     VARCHAR(128) = NULL,
    @ItemType INT = 0,
    @Serial   BIGINT = 0,
    @UsedInfo INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_Muun_Period
    SET UsedInfo = ISNULL(@UsedInfo, 0)
    WHERE Name = @Name AND ItemType = @ItemType AND Serial = @Serial;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_PentagramInfoDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PentagramInfoDelete];
GO
CREATE PROCEDURE dbo.[IGC_PentagramInfoDelete]
    @UserGuid   INT = 0,
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @JewelPos   INT = 0,
    @JewelIndex INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PentagramInfo
    WHERE AccountID = @AccountID AND Name = @Name AND JewelPos = @JewelPos AND JewelIndex = @JewelIndex;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_PentagramInfoSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PentagramInfoSelect];
GO
CREATE PROCEDURE dbo.[IGC_PentagramInfoSelect]
    @UserGuid  INT = 0,
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @JewelPos  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT JewelIndex, ItemType, ItemIndex, MainAttribute, JewelLevel,
           Rank1, Rank1Level, Rank2, Rank2Level, Rank3, Rank3Level, Rank4, Rank4Level, Rank5, Rank5Level, SetOption
    FROM dbo.IGC_PentagramInfo
    WHERE AccountID = @AccountID AND Name = @Name AND JewelPos = @JewelPos;
END
GO

IF OBJECT_ID(N'dbo.IGC_PentagramInfoSelectOne', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PentagramInfoSelectOne];
GO
CREATE PROCEDURE dbo.[IGC_PentagramInfoSelectOne]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @JewelPos   INT = 0,
    @JewelIndex INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT JewelIndex, ItemType, ItemIndex, MainAttribute, JewelLevel,
           Rank1, Rank1Level, Rank2, Rank2Level, Rank3, Rank3Level, Rank4, Rank4Level, Rank5, Rank5Level, SetOption
    FROM dbo.IGC_PentagramInfo
    WHERE AccountID = @AccountID AND Name = @Name AND JewelPos = @JewelPos AND JewelIndex = @JewelIndex;
END
GO

IF OBJECT_ID(N'dbo.IGC_PentagramInfoUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PentagramInfoUpdate];
GO
CREATE PROCEDURE dbo.[IGC_PentagramInfoUpdate]
    @UserGuid      INT = 0,
    @AccountID     VARCHAR(128) = NULL,
    @Name          VARCHAR(128) = NULL,
    @JewelPos      INT = 0,
    @JewelIndex    INT = 0,
    @ItemType      INT = 0,
    @ItemIndex     INT = 0,
    @MainAttribute INT = 0,
    @JewelLevel    INT = 0,
    @Rank1         INT = 0, @Rank1Level INT = 0,
    @Rank2         INT = 0, @Rank2Level INT = 0,
    @Rank3         INT = 0, @Rank3Level INT = 0,
    @Rank4         INT = 0, @Rank4Level INT = 0,
    @Rank5         INT = 0, @Rank5Level INT = 0,
    @SetOption     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_PentagramInfo WHERE AccountID = @AccountID AND Name = @Name AND JewelPos = @JewelPos AND JewelIndex = @JewelIndex)
        UPDATE dbo.IGC_PentagramInfo
        SET UserGuid = ISNULL(@UserGuid, 0),
            ItemType = ISNULL(@ItemType, 0), ItemIndex = ISNULL(@ItemIndex, 0),
            MainAttribute = ISNULL(@MainAttribute, 0), JewelLevel = ISNULL(@JewelLevel, 0),
            Rank1 = ISNULL(@Rank1, 0), Rank1Level = ISNULL(@Rank1Level, 0),
            Rank2 = ISNULL(@Rank2, 0), Rank2Level = ISNULL(@Rank2Level, 0),
            Rank3 = ISNULL(@Rank3, 0), Rank3Level = ISNULL(@Rank3Level, 0),
            Rank4 = ISNULL(@Rank4, 0), Rank4Level = ISNULL(@Rank4Level, 0),
            Rank5 = ISNULL(@Rank5, 0), Rank5Level = ISNULL(@Rank5Level, 0),
            SetOption = ISNULL(@SetOption, 0)
        WHERE AccountID = @AccountID AND Name = @Name AND JewelPos = @JewelPos AND JewelIndex = @JewelIndex;
    ELSE
        INSERT INTO dbo.IGC_PentagramInfo (UserGuid, AccountID, Name, JewelPos, JewelIndex, ItemType, ItemIndex, MainAttribute, JewelLevel, Rank1, Rank1Level, Rank2, Rank2Level, Rank3, Rank3Level, Rank4, Rank4Level, Rank5, Rank5Level, SetOption)
        VALUES (ISNULL(@UserGuid, 0), @AccountID, @Name, ISNULL(@JewelPos, 0), ISNULL(@JewelIndex, 0), ISNULL(@ItemType, 0), ISNULL(@ItemIndex, 0), ISNULL(@MainAttribute, 0), ISNULL(@JewelLevel, 0), ISNULL(@Rank1, 0), ISNULL(@Rank1Level, 0), ISNULL(@Rank2, 0), ISNULL(@Rank2Level, 0), ISNULL(@Rank3, 0), ISNULL(@Rank3Level, 0), ISNULL(@Rank4, 0), ISNULL(@Rank4Level, 0), ISNULL(@Rank5, 0), ISNULL(@Rank5Level, 0), ISNULL(@SetOption, 0));
    SELECT CAST(0 AS INT) AS [Result], @UserGuid AS [UserGuid], @AccountID AS [AccountID], @Name AS [Name], @JewelPos AS [JewelPos];
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_LoadAllStores', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PersonalStore_LoadAllStores];
GO
CREATE PROCEDURE dbo.[IGC_PersonalStore_LoadAllStores]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT id, account, name, store_title,
           offer_id_1, offer_id_2, offer_id_3, offer_id_4, offer_id_5,
           offer_id_6, offer_id_7, offer_id_8, offer_id_9, offer_id_10,
           offer_id_11, offer_id_12, offer_id_13, offer_id_14, offer_id_15,
           offer_id_16, offer_id_17, offer_id_18, offer_id_19, offer_id_20
    FROM dbo.IGC_PersonalStore_Info;
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_LoadItem', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PersonalStore_LoadItem];
GO
CREATE PROCEDURE dbo.[IGC_PersonalStore_LoadItem]
    @ItemId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT item_type, item_index, item_level, item_durability, item_skill, item_luck,
           item_option, item_exc_option, item_set_option, item_option_ex, item_joh_option,
           item_socket_1, item_socket_2, item_socket_3, item_socket_4, item_socket_5,
           item_socket_bonus, item_optslot_1, item_optslot_2, item_optslot_3,
           item_serial, item_muun_expire
    FROM dbo.IGC_PersonalStore_Items
    WHERE id = @ItemId;
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_LoadOffer', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PersonalStore_LoadOffer];
GO
CREATE PROCEDURE dbo.[IGC_PersonalStore_LoadOffer]
    @OfferId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT offer_type, price_money, price_bless, price_soul,
           item_id_1, item_id_2, item_id_3, item_id_4, item_id_5
    FROM dbo.IGC_PersonalStore_Offer
    WHERE id = @OfferId;
END
GO

IF OBJECT_ID(N'dbo.IGC_PlayTimeEventLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PlayTimeEventLoad];
GO
CREATE PROCEDURE dbo.[IGC_PlayTimeEventLoad]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT CompleteGrade, ItemRecvGrade, PlayTime
    FROM dbo.IGC_PlayTimeEvent
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_PlayTimeEventSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PlayTimeEventSave];
GO
CREATE PROCEDURE dbo.[IGC_PlayTimeEventSave]
    @Name          VARCHAR(128) = NULL,
    @CompleteGrade INT = 0,
    @ItemRecvGrade INT = 0,
    @PlayTime      INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_PlayTimeEvent WHERE Name = @Name)
        UPDATE dbo.IGC_PlayTimeEvent SET CompleteGrade = ISNULL(@CompleteGrade, 0), ItemRecvGrade = ISNULL(@ItemRecvGrade, 0), PlayTime = ISNULL(@PlayTime, 0) WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_PlayTimeEvent (Name, CompleteGrade, ItemRecvGrade, PlayTime) VALUES (@Name, ISNULL(@CompleteGrade, 0), ISNULL(@ItemRecvGrade, 0), ISNULL(@PlayTime, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_RealmItemDropReset', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_RealmItemDropReset];
GO
CREATE PROCEDURE dbo.[IGC_RealmItemDropReset]
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_RealmItemDrop;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_RealmItemDropUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_RealmItemDropUpdate];
GO
CREATE PROCEDURE dbo.[IGC_RealmItemDropUpdate]
    @DropID    INT = 0,
    @DropCount INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_RealmItemDrop WHERE item_drop_id = @DropID)
        UPDATE dbo.IGC_RealmItemDrop SET item_drop_count = ISNULL(@DropCount, 0) WHERE item_drop_id = @DropID;
    ELSE
        INSERT INTO dbo.IGC_RealmItemDrop (item_drop_id, item_drop_count) VALUES (@DropID, ISNULL(@DropCount, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ResetInfoLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ResetInfoLoad];
GO
CREATE PROCEDURE dbo.[IGC_ResetInfoLoad]
    @CharacterId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT resets_today FROM dbo.IGC_ResetInfo WHERE CharacterId = @CharacterId;
END
GO

IF OBJECT_ID(N'dbo.IGC_ResetInfoReset', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ResetInfoReset];
GO
CREATE PROCEDURE dbo.[IGC_ResetInfoReset]
    @CharacterId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_ResetInfo SET resets_today = 0 WHERE CharacterId = @CharacterId;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_ResetInfoSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ResetInfoSave];
GO
CREATE PROCEDURE dbo.[IGC_ResetInfoSave]
    @CharacterId INT = 0,
    @ResetsToday INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ResetInfo WHERE CharacterId = @CharacterId)
        UPDATE dbo.IGC_ResetInfo SET resets_today = ISNULL(@ResetsToday, 0) WHERE CharacterId = @CharacterId;
    ELSE
        INSERT INTO dbo.IGC_ResetInfo (CharacterId, resets_today) VALUES (@CharacterId, ISNULL(@ResetsToday, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SaveAutoStat', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SaveAutoStat];
GO
CREATE PROCEDURE dbo.[IGC_SaveAutoStat]
    @CharacterId      INT = 0,
    @Enabled          INT = 0,
    @Percentage       INT = 0,
    @StopAtTarget     INT = 0,
    @FreePointsMin    INT = 0,
    @StrVal INT = 0, @DexVal INT = 0, @VitVal INT = 0, @EneVal INT = 0, @CmdVal INT = 0,
    @StrTgt INT = 0, @DexTgt INT = 0, @VitTgt INT = 0, @EneTgt INT = 0, @CmdTgt INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_AutoStat WHERE CharacterId = @CharacterId)
        UPDATE dbo.IGC_AutoStat
        SET enabled = ISNULL(@Enabled, 0), percentage = ISNULL(@Percentage, 0), stop_at_target = ISNULL(@StopAtTarget, 0), free_points_min = ISNULL(@FreePointsMin, 0),
            strength_val = ISNULL(@StrVal, 0), dexterity_val = ISNULL(@DexVal, 0), vitality_val = ISNULL(@VitVal, 0), energy_val = ISNULL(@EneVal, 0), command_val = ISNULL(@CmdVal, 0),
            strength_target = ISNULL(@StrTgt, 0), dexterity_target = ISNULL(@DexTgt, 0), vitality_target = ISNULL(@VitTgt, 0), energy_target = ISNULL(@EneTgt, 0), command_target = ISNULL(@CmdTgt, 0)
        WHERE CharacterId = @CharacterId;
    ELSE
        INSERT INTO dbo.IGC_AutoStat (CharacterId, enabled, percentage, stop_at_target, free_points_min, strength_val, dexterity_val, vitality_val, energy_val, command_val, strength_target, dexterity_target, vitality_target, energy_target, command_target)
        VALUES (@CharacterId, ISNULL(@Enabled, 0), ISNULL(@Percentage, 0), ISNULL(@StopAtTarget, 0), ISNULL(@FreePointsMin, 0), ISNULL(@StrVal, 0), ISNULL(@DexVal, 0), ISNULL(@VitVal, 0), ISNULL(@EneVal, 0), ISNULL(@CmdVal, 0), ISNULL(@StrTgt, 0), ISNULL(@DexTgt, 0), ISNULL(@VitTgt, 0), ISNULL(@EneTgt, 0), ISNULL(@CmdTgt, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SaveGuideQuestInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SaveGuideQuestInfo];
GO
CREATE PROCEDURE dbo.[IGC_SaveGuideQuestInfo]
    @CharacterId INT = 0,
    @QuestId     INT = 0,
    @Count       INT = 0,
    @State       INT = 0,
    @Date        BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_GuideQuestInfo WHERE CharacterId = @CharacterId AND quest_id = @QuestId)
        UPDATE dbo.IGC_GuideQuestInfo SET [count] = ISNULL(@Count, 0), [state] = ISNULL(@State, 0), [date] = ISNULL(@Date, 0) WHERE CharacterId = @CharacterId AND quest_id = @QuestId;
    ELSE
        INSERT INTO dbo.IGC_GuideQuestInfo (CharacterId, quest_id, [count], [state], [date]) VALUES (@CharacterId, @QuestId, ISNULL(@Count, 0), ISNULL(@State, 0), ISNULL(@Date, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SaveItemBankInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SaveItemBankInfo];
GO
CREATE PROCEDURE dbo.[IGC_SaveItemBankInfo]
    @CharacterID INT = 0,
    @BankType    INT = 0,
    @BankLevel   INT = 0,
    @ItemCount   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ItemBank WHERE CharacterID = @CharacterID AND bank_type = @BankType)
        UPDATE dbo.IGC_ItemBank SET bank_level = ISNULL(@BankLevel, 0), cur_item_count = ISNULL(@ItemCount, 0) WHERE CharacterID = @CharacterID AND bank_type = @BankType;
    ELSE
        INSERT INTO dbo.IGC_ItemBank (CharacterID, bank_type, bank_level, cur_item_count) VALUES (@CharacterID, @BankType, ISNULL(@BankLevel, 0), ISNULL(@ItemCount, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SaveMonsterKillCountData', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SaveMonsterKillCountData];
GO
CREATE PROCEDURE dbo.[IGC_SaveMonsterKillCountData]
    @CharacterId INT = 0,
    @MonsterId   INT = 0,
    @KillCount   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MonsterKillCount WHERE CharacterId = @CharacterId AND monster_id = @MonsterId)
        UPDATE dbo.IGC_MonsterKillCount SET kill_count = ISNULL(@KillCount, 0) WHERE CharacterId = @CharacterId AND monster_id = @MonsterId;
    ELSE
        INSERT INTO dbo.IGC_MonsterKillCount (CharacterId, monster_id, kill_count) VALUES (@CharacterId, @MonsterId, ISNULL(@KillCount, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SaveMuQuestInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SaveMuQuestInfo];
GO
CREATE PROCEDURE dbo.[IGC_SaveMuQuestInfo]
    @CharacterId INT = 0,
    @QuestId     INT = 0,
    @State       INT = 0,
    @Objective   INT = 0,
    @Date        BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MuQuestInfo WHERE CharacterId = @CharacterId AND quest_id = @QuestId)
        UPDATE dbo.IGC_MuQuestInfo SET [state] = ISNULL(@State, 0), objective = ISNULL(@Objective, 0), [date] = ISNULL(@Date, 0) WHERE CharacterId = @CharacterId AND quest_id = @QuestId;
    ELSE
        INSERT INTO dbo.IGC_MuQuestInfo (CharacterId, quest_id, [state], objective, [date]) VALUES (@CharacterId, @QuestId, ISNULL(@State, 0), ISNULL(@Objective, 0), ISNULL(@Date, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetDeleteMuRummy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetDeleteMuRummy];
GO
CREATE PROCEDURE dbo.[IGC_SetDeleteMuRummy]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_MuRummy WHERE AccountID = @AccountID AND Name = @Name;
    DELETE FROM dbo.IGC_MuRummyInfo WHERE AccountID = @AccountID AND Name = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetInsertMuRummy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetInsertMuRummy];
GO
CREATE PROCEDURE dbo.[IGC_SetInsertMuRummy]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Number    INT = 0,
    @Color     INT = 0,
    @Position  INT = 0,
    @Status    INT = 0,
    @Sequence  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MuRummy WHERE AccountID = @AccountID AND Name = @Name AND mSequence = @Sequence)
        UPDATE dbo.IGC_MuRummy
        SET mNumber = ISNULL(@Number, 0), mColor = ISNULL(@Color, 0), mPosition = ISNULL(@Position, 0), mStatus = ISNULL(@Status, 0)
        WHERE AccountID = @AccountID AND Name = @Name AND mSequence = @Sequence;
    ELSE
        INSERT INTO dbo.IGC_MuRummy (AccountID, Name, mSequence, mColor, mNumber, mPosition, mStatus)
        VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@Sequence, 0), ISNULL(@Color, 0), ISNULL(@Number, 0), ISNULL(@Position, 0), ISNULL(@Status, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetSaveMuRummyInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetSaveMuRummyInfo];
GO
CREATE PROCEDURE dbo.[IGC_SetSaveMuRummyInfo]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @TotalScore INT = 0,
    @GameType   INT = 0,
    @SPUseCnt   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MuRummyInfo WHERE AccountID = @AccountID AND Name = @Name)
        UPDATE dbo.IGC_MuRummyInfo
        SET mTotalScore = ISNULL(@TotalScore, 0), mGameType = ISNULL(@GameType, 0), mSPUseCnt = ISNULL(@SPUseCnt, 0)
        WHERE AccountID = @AccountID AND Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_MuRummyInfo (AccountID, Name, mTotalScore, mGameType, mSPUseCnt)
        VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@TotalScore, 0), ISNULL(@GameType, 0), ISNULL(@SPUseCnt, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetSaveMuRummyLog', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetSaveMuRummyLog];
GO
CREATE PROCEDURE dbo.[IGC_SetSaveMuRummyLog]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Score     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.IGC_MuRummyLog (AccountID, Name, Score, LogDate)
    VALUES (LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@Score, 0), GETDATE());
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetSaveRestoreInventory', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetSaveRestoreInventory];
GO
CREATE PROCEDURE dbo.[IGC_SetSaveRestoreInventory]
    @AccountID VARCHAR(10) = NULL,
    @Name      VARCHAR(10) = NULL,
    @Inventory VARBINARY(MAX) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_RestoreInventory WHERE Name = @Name)
    BEGIN
        UPDATE dbo.IGC_RestoreInventory
        SET Inventory = @Inventory
        WHERE Name = @Name;
    END
    ELSE
    BEGIN
        INSERT INTO dbo.IGC_RestoreInventory (Name, Inventory)
        VALUES (@Name, @Inventory);
    END
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetSelectMuRummy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetSelectMuRummy];
GO
CREATE PROCEDURE dbo.[IGC_SetSelectMuRummy]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ISNULL(i.mTotalScore, 0) AS mTotalScore,
           ISNULL(i.mGameType, 0) AS mGameType,
           ISNULL(i.mSPUseCnt, 0) AS mSPUseCnt,
           c.mColor, c.mNumber, c.mPosition, c.mStatus, c.mSequence
    FROM dbo.IGC_MuRummy c
    LEFT JOIN dbo.IGC_MuRummyInfo i ON i.AccountID = c.AccountID AND i.Name = c.Name
    WHERE c.AccountID = @AccountID AND c.Name = @Name
    ORDER BY c.mSequence ASC;
END
GO

IF OBJECT_ID(N'dbo.IGC_SetUpdateMuRummy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetUpdateMuRummy];
GO
CREATE PROCEDURE dbo.[IGC_SetUpdateMuRummy]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Position  INT = 0,
    @Status    INT = 0,
    @Sequence  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_MuRummy
    SET mPosition = ISNULL(@Position, 0), mStatus = ISNULL(@Status, 0)
    WHERE AccountID = @AccountID AND Name = @Name AND mSequence = @Sequence;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_Set_ManualPlayServer_PlayTime', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_Set_ManualPlayServer_PlayTime];
GO
CREATE PROCEDURE dbo.[IGC_Set_ManualPlayServer_PlayTime]
    @Name   VARCHAR(128) = NULL,
    @Value1 BIGINT = 0,
    @Value2 BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_ManualPlay_PlayTime WHERE Name = @Name)
        UPDATE dbo.IGC_ManualPlay_PlayTime SET Value1 = ISNULL(@Value1, 0), Value2 = ISNULL(@Value2, 0) WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_ManualPlay_PlayTime (Name, Value1, Value2) VALUES (@Name, ISNULL(@Value1, 0), ISNULL(@Value2, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_WingCoreInfoDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_WingCoreInfoDelete];
GO
CREATE PROCEDURE dbo.[IGC_WingCoreInfoDelete]
    @UserGuid  INT = 0,
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Storage   INT = 0,
    @CoreIndex INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_WingCoreInfo
    WHERE AccountID = @AccountID AND Name = @Name AND [Storage] = @Storage AND CoreIndex = @CoreIndex;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_WingCoreInfoSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_WingCoreInfoSelect];
GO
CREATE PROCEDURE dbo.[IGC_WingCoreInfoSelect]
    @UserGuid  INT = 0,
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Storage   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT CoreIndex, ItemType, CoreLevel, Option1, Option2
    FROM dbo.IGC_WingCoreInfo
    WHERE AccountID = @AccountID AND Name = @Name AND [Storage] = @Storage;
END
GO

IF OBJECT_ID(N'dbo.IGC_WingCoreInfoSelectOne', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_WingCoreInfoSelectOne];
GO
CREATE PROCEDURE dbo.[IGC_WingCoreInfoSelectOne]
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Storage   INT = 0,
    @CoreIndex INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT CoreIndex, ItemType, CoreLevel, Option1, Option2
    FROM dbo.IGC_WingCoreInfo
    WHERE AccountID = @AccountID AND Name = @Name AND [Storage] = @Storage AND CoreIndex = @CoreIndex;
END
GO

IF OBJECT_ID(N'dbo.IGC_WingCoreInfoUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_WingCoreInfoUpdate];
GO
CREATE PROCEDURE dbo.[IGC_WingCoreInfoUpdate]
    @UserGuid  INT = 0,
    @AccountID VARCHAR(128) = NULL,
    @Name      VARCHAR(128) = NULL,
    @Storage   INT = 0,
    @CoreIndex INT = 0,
    @ItemType  INT = 0,
    @CoreLevel INT = 0,
    @Option1   INT = 0,
    @Option2   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_WingCoreInfo WHERE AccountID = @AccountID AND Name = @Name AND [Storage] = @Storage AND CoreIndex = @CoreIndex)
        UPDATE dbo.IGC_WingCoreInfo
        SET UserGuid = ISNULL(@UserGuid, 0), ItemType = ISNULL(@ItemType, 0), CoreLevel = ISNULL(@CoreLevel, 0), Option1 = ISNULL(@Option1, 0), Option2 = ISNULL(@Option2, 0)
        WHERE AccountID = @AccountID AND Name = @Name AND [Storage] = @Storage AND CoreIndex = @CoreIndex;
    ELSE
        INSERT INTO dbo.IGC_WingCoreInfo (UserGuid, AccountID, Name, [Storage], CoreIndex, ItemType, CoreLevel, Option1, Option2)
        VALUES (ISNULL(@UserGuid, 0), @AccountID, @Name, ISNULL(@Storage, 0), ISNULL(@CoreIndex, 0), ISNULL(@ItemType, 0), ISNULL(@CoreLevel, 0), ISNULL(@Option1, 0), ISNULL(@Option2, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SkinShop_Load', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SkinShop_Load];
GO
CREATE PROCEDURE dbo.[IGC_SkinShop_Load]
    @CharId INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT
        SkinId,
        CAST(Permanent AS INT) AS Permanent,
        CASE
            WHEN Permanent = 1 THEN 0
            WHEN ExpireAt IS NULL OR ExpireAt <= GETDATE() THEN 0
            ELSE DATEDIFF(SECOND, GETDATE(), ExpireAt)
        END AS SecondsLeft,
        CAST(Active AS INT) AS Active
    FROM dbo.IGC_SkinShop
    WHERE CharId = @CharId;
END
GO

IF OBJECT_ID(N'dbo.IGC_SkinShop_SetActive', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SkinShop_SetActive];
GO
CREATE PROCEDURE dbo.[IGC_SkinShop_SetActive]
    @CharId INT,
    @SkinId INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_SkinShop
    SET Active = CASE WHEN SkinId = @SkinId THEN 1 ELSE 0 END
    WHERE CharId = @CharId;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_SkinShop_Grant', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SkinShop_Grant];
GO
CREATE PROCEDURE dbo.[IGC_SkinShop_Grant]
    @CharId   INT,
    @SkinId   INT,
    @Seconds  INT,
    @OptIndex INT,
    @Price    INT,
    @Coin     INT
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Now DATETIME2 = GETDATE();

    IF EXISTS (SELECT 1 FROM dbo.IGC_SkinShop WHERE CharId = @CharId AND SkinId = @SkinId)
    BEGIN
        UPDATE dbo.IGC_SkinShop
        SET
            Permanent   = CASE WHEN @Seconds <= 0 THEN 1 ELSE Permanent END,
            ExpireAt    = CASE
                              WHEN @Seconds <= 0 OR Permanent = 1 THEN NULL
                              ELSE DATEADD(SECOND, @Seconds, CASE WHEN ExpireAt > @Now THEN ExpireAt ELSE @Now END)
                          END,
            OptionIndex = @OptIndex,
            LastPrice   = @Price,
            LastCoin    = @Coin
        WHERE CharId = @CharId AND SkinId = @SkinId;
    END
    ELSE
    BEGIN
        INSERT INTO dbo.IGC_SkinShop (CharId, SkinId, Permanent, ExpireAt, Active, OptionIndex, LastPrice, LastCoin)
        VALUES (
            @CharId,
            @SkinId,
            CASE WHEN @Seconds <= 0 THEN 1 ELSE 0 END,
            CASE WHEN @Seconds <= 0 THEN NULL ELSE DATEADD(SECOND, @Seconds, @Now) END,
            0,
            @OptIndex,
            @Price,
            @Coin
        );
    END
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_CoinExchange_LoadDaily', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CoinExchange_LoadDaily];
GO
CREATE PROCEDURE dbo.[IGC_CoinExchange_LoadDaily]
    @CharId INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ISNULL(SUM(SpentWCoin), 0) AS UsedWCoin
    FROM dbo.IGC_CoinExchangeHistory
    WHERE CharId = @CharId AND CreatedAt >= CAST(GETDATE() AS DATE);
END
GO

IF OBJECT_ID(N'dbo.IGC_CoinExchange_LoadHistory', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CoinExchange_LoadHistory];
GO
CREATE PROCEDURE dbo.[IGC_CoinExchange_LoadHistory]
    @CharId  INT,
    @MaxRows INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP (@MaxRows)
        CONVERT(VARCHAR(16), CreatedAt, 120) AS ConvertLabel,
        SpentWCoin,
        GainedRuud
    FROM dbo.IGC_CoinExchangeHistory
    WHERE CharId = @CharId
    ORDER BY Id DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_CoinExchange_AddConversion', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CoinExchange_AddConversion];
GO
CREATE PROCEDURE dbo.[IGC_CoinExchange_AddConversion]
    @CharId INT,
    @Amount INT,
    @Gained INT
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.IGC_CoinExchangeHistory (CharId, SpentWCoin, GainedRuud)
    VALUES (@CharId, @Amount, @Gained);
    RETURN 0;
END
GO
