# DataServer_EXE (`IGC.DataServer.exe`)

Catálogo de endereços, protocolos internos e estruturas do **DataServer** (`zSources/DataServer/`).

---

## Metadados do Binário

- **Projeto C++:** `zSources/DataServer/DataServer.vcxproj` (`zSources/DataServer.sln`)
- **Versão / Build:** `22.1.1.0` (`DATASERVER_VERSION`) — *dados/configs em `MuServer/` atualizados para **Season 22 Part 1-3**, enquanto o projeto C++ permanece na base `22.1.1.0`*
- **Arquitetura / ABI:** `x64`, `stdcpp17`, `/MTd` (Debug) / `/MT` (Release, com `Optimization=Disabled` e macro `EF`), ODBC (`odbc32.lib`, `odbccp32.lib`), Boost `1.63`
- **Módulos internos:** JoinServer, DataServer e ExDataServer (suporta modo `IsBattleCoreServer = 1`)

---

## Pontos Confirmados no Código-Fonte

- **String de versão:** `"22.1.1.0"` definida em `zSources/DataServer/StdAfx.h` (`DATASERVER_VERSION`).
- **Principais arquivos de protocolo:** `ProtocolCore.cpp`, `DSprotocol.cpp`, `DSprotocol2.cpp`, `DSprotocol2_C3.cpp`, `DSprotocolExt*.cpp`, `EDSprotocol.cpp`, `Sprotocol.cpp`, `Fprotocol.cpp`.
- **Validação de `IGC_Config` (`db_version`):**
  - `CDataServerProtocol::Init` (`zSources/DataServer/DSprotocol.cpp:503`): exige `2.5.0` quando `IsBattleCoreServer = 1` (`BattleCore`) e `2.5.1` quando `IsBattleCoreServer = 0` (`MuOnline`).
  - `CLoginServerProtocol::Init` (`zSources/DataServer/Sprotocol.cpp:824-842`, dump `140068E58..140068EB9`): valida `AccountDB` exigindo `2.5.1` quando `CharacterDB == AccountDB` e `2.5.0` quando separados; em modo BattleCore (`IsBattleCoreServer = 1`), aceita tanto `2.5.0` (`Me_MuOnline`) quanto `2.5.1` (`MuOnline` unificado).
  - `CRankingDB::Connect` (`zSources/DataServer/RankingDB.cpp:39`): exige `2.5.0` em `RankingDB` (`Ranking` / `BattleCore`).

---

## Funções, Globais e Opcodes a Catalogar

> **Instrução:** registre aqui quaisquer endereços, structs de pacotes ou queries SQL mapeadas durante análises do `IGC.DataServer.exe` seguindo [TEMPLATE.md](TEMPLATE.md).

## Chợ cá nhân: người bán mất đồ và tiền (2026-12-27)

Tìm bằng [BotTest](BotTest.md).

- **Hiện tượng:** người mua trả zen và nhận đồ, người bán không được báo, không có tiền trong Gremory Case; rút món hàng về cũng bị từ chối (kết quả 0) dù cửa hàng đã đóng.
- **Nguyên nhân:** `PersonalStoreDS.cpp InsertLog` (dump `14005EC00`) ghi 16 giá trị theo thứ tự cột vào `IGC_PersonalStore_Log`. Bảng tạo từ `Database/03_CharacterDB_Tables_S22.sql` bản đầu chỉ có 7 cột, nên mọi lệnh ghi lỗi `8101`. Bước chốt mua bán và bước rút hàng chỉ chạy tiếp khi ghi nhật ký được.
- **Sửa:** `Database/11_Fix_PersonalStore_Log.sql` tạo lại bảng đúng 16 cột (bảng cũ có dữ liệu thì đổi tên giữ lại); `03_*.sql` cũng đã sửa. Chạy được khi server đang bật.
- **Đã thử** trên database sao chép: bán 800.000, người bán nhận 792.000 (thuế 1 %, `Common.ini ZenTaxRate`); rút hàng về Gremory Case được.
- **Đã quét mọi câu SQL** của `zSources/DataServer` (số giá trị, tên cột, tên bảng) với database đang dùng: chỉ bảng này lệch.

## Đọc log SQL (2026-12-27)

- `SQL_LOG\<ngày>_SQL_DataServer*.log` ghi **mọi** câu lệnh gửi tới SQL Server, không phải danh sách lỗi. Lỗi thật có `[SQL Error]` hoặc `SQLSTATE` (`Query.cpp`), và hiện cả ở `LOG\`.
- 27/12 16:30-17:55, 24 bot: 55.399 câu lệnh, 0 lỗi; mọi thủ tục và bảng được gọi đều có trong database.
- Lọc nhanh: `Select-String -Path "C:\MuServer\1. DataServer\SQL_LOG\*.log" -Pattern "SQL Error|SQLSTATE"`.
