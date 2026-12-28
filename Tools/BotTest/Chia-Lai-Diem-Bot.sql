-- Gives the bot characters of the energy classes their stat points anew: older bots put them into strength and could not hold a staff,
-- the Dark Wizards had none for robe and staff. The sum of the four stats stays the same. Only bots whose account is offline and whose energy is
-- below a third of the sum or whose strength is below 60.
--   sqlcmd -S <server> -E -b -I -d <CharacterDB> -i Chia-Lai-Diem-Bot.sql
SET NOCOUNT ON; SET XACT_ABORT ON;

DECLARE @Done TABLE (Name varchar(10), S0 int, A0 int, V0 int, E0 int, S1 int, A1 int, V1 int, E1 int);

BEGIN TRANSACTION;

UPDATE c SET Strength = n.S, Dexterity = n.A, Vitality = n.V, Energy = t.Total - n.S - n.A - n.V
OUTPUT inserted.Name, deleted.Strength, deleted.Dexterity, deleted.Vitality, deleted.Energy, inserted.Strength, inserted.Dexterity, inserted.Vitality, inserted.Energy INTO @Done
FROM dbo.Character c
CROSS APPLY (SELECT CONVERT(int, c.Strength) + c.Dexterity + c.Vitality + c.Energy AS Total) t
CROSS APPLY (SELECT CASE WHEN 60 + c.cLevel / 3 < t.Total * 3 / 10 THEN 60 + c.cLevel / 3 ELSE t.Total * 3 / 10 END AS S, t.Total * 14 / 100 AS A, t.Total * 21 / 100 AS V) n
WHERE c.AccountID LIKE 'bottest[0-9][0-9]' AND c.Name LIKE 'Bot%' AND c.Name NOT LIKE 'BotMo%'
	AND c.Class / 16 IN (0, 5, 8, 10, 11, 12, 14) AND c.cLevel >= 100 AND (c.Energy * 3 < t.Total OR c.Strength < 60)
	AND NOT EXISTS (SELECT 1 FROM dbo.MEMB_STAT s WHERE s.memb___id = c.AccountID COLLATE DATABASE_DEFAULT AND s.ConnectStat <> 0);

IF EXISTS (SELECT 1 FROM @Done WHERE S0 + A0 + V0 + E0 <> S1 + A1 + V1 + E1 OR S1 < 1 OR A1 < 1 OR V1 < 1 OR E1 < 1)
BEGIN ROLLBACK; RAISERROR('the sum changed, nothing written', 16, 1); RETURN; END

COMMIT;
SELECT * FROM @Done ORDER BY Name;
