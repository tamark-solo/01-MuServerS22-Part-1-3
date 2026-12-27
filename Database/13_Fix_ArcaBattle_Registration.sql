-- Arca Battle: a guild without Signs of Lord could never register them (the procedure answered "250 guilds are registered already"),
-- so no guild got a rank and nobody could join; the other answers now have the numbers the GameServer expects.
-- Run once in the character database: sqlcmd -S .\SQLEXPRESS -E -d <CharacterDB> -i Database\13_Fix_ArcaBattle_Registration.sql
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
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
