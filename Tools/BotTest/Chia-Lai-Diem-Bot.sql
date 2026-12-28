-- Gives the points of the bot characters back: every stat returns to the value of a new character of the class, the rest becomes free points.
-- BotTest then spends them by the table of the 16 classes (Builds.cpp) in the first minutes after the login. The sum stays the same.
-- Only bot characters (Bot..., accounts bottest01..99) from level 10 on whose account is offline.
--   sqlcmd -S <server> -E -b -I -d <CharacterDB> -i Chia-Lai-Diem-Bot.sql
SET NOCOUNT ON; SET XACT_ABORT ON;

DECLARE @Done TABLE (Name varchar(10), Class int, Lv int, Before int, Free int, After int);

BEGIN TRANSACTION;

UPDATE c SET Strength = d.Strength, Dexterity = d.Dexterity, Vitality = d.Vitality, Energy = d.Energy, Leadership = d.Leadership, LevelUpPoint = c.LevelUpPoint + t.Total - b.Total
OUTPUT inserted.Name, inserted.Class / 16, inserted.cLevel,
	CONVERT(int, deleted.Strength) + deleted.Dexterity + deleted.Vitality + deleted.Energy + deleted.Leadership + deleted.LevelUpPoint, inserted.LevelUpPoint,
	CONVERT(int, inserted.Strength) + inserted.Dexterity + inserted.Vitality + inserted.Energy + inserted.Leadership + inserted.LevelUpPoint INTO @Done
FROM dbo.Character c
JOIN dbo.DefaultClassType d ON d.Class = c.Class / 16 * 16
CROSS APPLY (SELECT CONVERT(int, c.Strength) + c.Dexterity + c.Vitality + c.Energy + c.Leadership AS Total) t
CROSS APPLY (SELECT CONVERT(int, d.Strength) + d.Dexterity + d.Vitality + d.Energy + d.Leadership AS Total) b
WHERE c.AccountID LIKE 'bottest[0-9][0-9]' AND c.Name LIKE 'Bot%' AND c.Name NOT LIKE 'BotMo%' AND c.cLevel >= 10
	AND c.Strength >= d.Strength AND c.Dexterity >= d.Dexterity AND c.Vitality >= d.Vitality AND c.Energy >= d.Energy AND c.Leadership >= d.Leadership
	AND NOT EXISTS (SELECT 1 FROM dbo.MEMB_STAT s WHERE s.memb___id = c.AccountID COLLATE DATABASE_DEFAULT AND s.ConnectStat <> 0);

IF EXISTS (SELECT 1 FROM @Done WHERE Before <> After OR Free < 0)
BEGIN ROLLBACK; RAISERROR('the sum changed, nothing written', 16, 1); RETURN; END

COMMIT;
SELECT * FROM @Done ORDER BY Name;
