//
// Created by 松鼠 on 2026/4/13.
//
#include "../include/btree.h"
#include "../include/page.h"
#include <assert.h>
#include <iostream>

void test_IndexScan() {
    std::string filename = "/Users/dxm/work/SQLite/codecrafters-sqlite-cpp/companies.db";
    uint32_t root_page = 4;
    std::string where_value = "eritrea";

    IndexScanner index_s(filename, root_page, where_value);
    auto res = index_s.GetRowIdlist();
    for (auto& r : res) {
        std::cout << r << " ";
    }
    std::cout << std::endl;
    std::cout <<"total number: " << res.size() << std::endl;

    // index_s.PrintIndexLeafPageInfo(1759);
}

void test_SelectExecutor() {
    SelectExecutor s("/Users/dxm/work/SQLite/codecrafters-sqlite-cpp/companies.db", "SELECT id, name FROM companies WHERE country = 'abd'");
    auto values = s.GetSelectResult();
    // 打印结果
    for (int i = 0; i < values.size(); i++){
        auto r = values[i];
        for (int j = 0; j < r.size(); j++){
            auto c = r[j];
            std::cout << c ;
            if (j < r.size() - 1) {
                std::cout << "|";
            }
        }
        if (i < values.size() - 1) {
            std::cout << std::endl;
        }
    }
}
// void test_GetIndexInfo() {
//     auto res = GetAllIndexInfo()
// }

void test_SelectExecutorCountryCases() {
    struct TestCase {
        std::string country;
        std::vector<std::vector<std::string>> expected;
    };

    std::vector<TestCase> cases = {
        {
            "niue",
            {{"1539514", "rocket systems ltd"}}
        },
        {
            "montserrat",
            {
                {"288999", "government of montserrat"},
                {"4472846", "university of science, arts & technology"},
                {"5316703", "the abella group llc"},
            }
        },
        {
            "eritrea",
            {
                {"121311", "unilink s.c."},
                {"2102438", "orange asmara it solutions"},
                {"5729848", "zara mining share company"},
                {"6634629", "asmara rental"},
            }
        },
        {
            "atlantis",
            {}
        }
    };

    for (const auto& tc : cases) {
        std::string sql = "SELECT id, name FROM companies WHERE country = '" + tc.country + "'";
        SelectExecutor executor("/Users/dxm/work/SQLite/codecrafters-sqlite-cpp/companies.db", sql);
        auto values = executor.GetSelectResult();
        assert(values == tc.expected);
    }

    // 大结果集用例：命中行数超过 200
    {
        SelectExecutor executor(
            "/Users/dxm/work/SQLite/codecrafters-sqlite-cpp/companies.db",
            "SELECT id, name FROM companies WHERE country = 'dominican republic'"
        );
        auto values = executor.GetSelectResult();
        assert(values.size() == 1881);
    }

    // 约 300 行的用例：同时校验行数和内容
    {
        SelectExecutor executor(
            "/Users/dxm/work/SQLite/codecrafters-sqlite-cpp/companies.db",
            "SELECT id, name FROM companies WHERE country = 'bahamas'"
        );
        auto values = executor.GetSelectResult();
        std::vector<std::vector<std::string>> expected = {
            {"25134", "mfconsulting"},
            {"29021", "altair technologies ltd."},
            {"52319", "verified services bahamas ltd"},
            {"61081", "bahamas realty"},
            {"121088", "downtown nassau partnership"},
            {"165293", "ports international"},
            {"175884", "templeton world charity foundation"},
            {"182287", "paradise island harbour resort"},
            {"187418", "center for sustainable development"},
            {"241146", "bahama rock limited"},
            {"247736", "touchstone advisory ltd"},
            {"266717", "bahamaslocal.com"},
            {"267827", "doctors hospital"},
            {"269751", "bahamas development bank"},
            {"273478", "islandz tours"},
            {"305388", "ark consultancy partners ltd."},
            {"317405", "comfort suites paradise island"},
            {"322061", "icor international systems"},
            {"326312", "wyndham nassau resort & crystal palace casino"},
            {"380360", "weiser asset management ltd."},
            {"435590", "tottenham hotspur ltd"},
            {"435700", "the winterbotham trust company limited"},
            {"444173", "newa techniek"},
            {"453444", "sheraton cable beach resort"},
            {"468038", "bahamas experience tours & transfers"},
            {"482480", "tr shipping denmark aps"},
            {"521290", "secure hosting ltd."},
            {"547270", "clairmont advisors ltd."},
            {"641237", "transfer solutions providers"},
            {"666107", "embassychain reserve"},
            {"672703", "remedial offshore limited"},
            {"675273", "bahamas first general insurance company limited"},
            {"675592", "my ocean ltd."},
            {"739321", "island real estate"},
            {"758435", "hasma capital advisors (uk) ltd"},
            {"789677", "lend a hand bahamas"},
            {"798932", "bahamas sexual violence & child abuse prevention"},
            {"800825", "zis, zundert internet solution"},
            {"803788", "poitier group"},
            {"818689", "durrant-harding real estate company ltd."},
            {"895631", "aetos holdings limited"},
            {"914811", "ballin' by da beach camps"},
            {"952701", "seo bahamas"},
            {"1002824", "bahamas waterfront properties"},
            {"1070693", "grand bahama shipyard"},
            {"1080086", "snapfin"},
            {"1089959", "eugene dupuch law school"},
            {"1097085", "clask.ic publications"},
            {"1141152", "the nassau guardian newspaper"},
            {"1175506", "royal star assurance"},
            {"1178439", "seatruck ferries ltd"},
            {"1275649", "tri-technology (bahamas), ltd."},
            {"1290263", "better homes & gardens real estate mcr bahamas group"},
            {"1324768", "samsonite brasil"},
            {"1410883", "keen i media ltd"},
            {"1422432", "cosmetics"},
            {"1476377", "princess margaret hospital"},
            {"1511957", "adworks multimedia marketing"},
            {"1512175", "global biomedical healthcare"},
            {"1521539", "n.u.a. insurance"},
            {"1522698", "cable bahamas ltd."},
            {"1526928", "the hair republic"},
            {"1541272", "i2design"},
            {"1559573", "burrows for elizabeth"},
            {"1560853", "global nexus telecom"},
            {"1582580", "irish blue & gold, inc."},
            {"1596563", "skybahamas airlines ltd."},
            {"1621906", "sx management"},
            {"1643335", "idb holland bv"},
            {"1674552", "hope town harbour lodge"},
            {"1682622", "global pacific"},
            {"1688251", "zonamerica"},
            {"1790917", "eyesoflove"},
            {"1798477", "trans island airways"},
            {"1807925", "john carey construction company"},
            {"1813889", "providence technology group bahamas"},
            {"1898712", "island industries ltd"},
            {"1924001", "mode iles ltd."},
            {"1937877", "rosewood at baha mar"},
            {"2004675", "trav creative"},
            {"2058325", "deltec"},
            {"2067735", "the ferguson technology group"},
            {"2071373", "dolphinesse"},
            {"2071687", "tropicbuzz"},
            {"2091042", "henry thayer company"},
            {"2115897", "odyssey aviation"},
            {"2118539", "grand hyatt at baha mar"},
            {"2152408", "machinery & energy limited"},
            {"2159473", "hottinger bank and trust"},
            {"2176937", "consultus (co ltd)"},
            {"2218603", "ipg family office limited"},
            {"2255824", "heritage education funds international"},
            {"2259513", "j.s. johnson insurance agents & brokers"},
            {"2283476", "maxmedia (pr)"},
            {"2294325", "blocc creatieve communicatie"},
            {"2325454", "tunauction"},
            {"2358234", "zeitgeist ventures"},
            {"2362781", "gunite pools of nassau"},
            {"2363435", "steamworxs®"},
            {"2370544", "old fort bay club"},
            {"2383615", "bahamas food services"},
            {"2386306", "aliv business collective"},
            {"2387549", "flying teeth"},
            {"2388912", "fidelity bank (bahamas) limited"},
            {"2390689", "palm cay"},
            {"2392010", "active liberal league"},
            {"2404715", "mckinney, bancroft & hughes"},
            {"2415592", "the bahamas financial services board"},
            {"2428635", "phoenix consultants ltd"},
            {"2440830", "synergy bahamas"},
            {"2442094", "xennix"},
            {"2450919", "q-tech communications"},
            {"2487487", "tpm realty svc"},
            {"2515070", "rubis bahamas ltd"},
            {"2517948", "rise bahamas"},
            {"2520940", "empower media productions"},
            {"2522156", "nuvu, inc."},
            {"2522238", "hedgebay trading corp."},
            {"2535659", "jarafel designs"},
            {"2562762", "loma management, ltd. | inc. | sas."},
            {"2617200", "bimini biological field station foundation"},
            {"2620962", "insurance management bahamas ltd"},
            {"2623409", "last mile communications ltd."},
            {"2674484", "boka group"},
            {"2710577", "five star cleaning company"},
            {"2746123", "solveit bahamas"},
            {"2749340", "hospitality marketing & management solutions"},
            {"2766422", "advantage business consultants bahamas"},
            {"2780558", "bahamas business solutions ltd."},
            {"2806014", "scorpion radio group"},
            {"2821045", "trenso"},
            {"2822639", "independent patroleum group"},
            {"2835904", "hotel corporation of the bahamas"},
            {"2843535", "kag engineering & construction co. ltd."},
            {"2914259", "isle media"},
            {"2918727", "mayfair capital, llc"},
            {"2940474", "intelligent business services"},
            {"2949512", "cfal (colina financial advisors limited)"},
            {"2956845", "baf global"},
            {"2962459", "bhm co ltd"},
            {"3004219", "meridian law chambers"},
            {"3068712", "e.p.i.c. technologies"},
            {"3125593", "renew bahamas limited"},
            {"3195595", "bahamasair holdings limited"},
            {"3236393", "walker strachan"},
            {"3241888", "tsh aero, inc."},
            {"3252460", "jp capital investments limited"},
            {"3260980", "paradise realty"},
            {"3287254", "mediatrix capital inc."},
            {"3294913", "nassau institute"},
            {"3295271", "bahamas oil refining company international limited"},
            {"3306371", "utilities regulation & competition authority (urca)"},
            {"3315149", "harry b. sands, lobosky and company"},
            {"3346796", "aqua group ltd. (bahamas)"},
            {"3350921", "clouds image"},
            {"3435914", "bahamas internet association"},
            {"3496084", "haagen"},
            {"3506667", "unlockbase"},
            {"3577959", "the bahamian studio"},
            {"3591139", "maypa technologies"},
            {"3600214", "damianos sotheby's international realty"},
            {"3612104", "the tree house clothing store"},
            {"3626187", "colina insurance limited"},
            {"3627893", "sunryse information management"},
            {"3628103", "techgroupamerica"},
            {"3649343", "euro-dutch trust bahamas limited"},
            {"3733186", "blue orchid advertising agency"},
            {"3753596", "commonwealth brewery ltd"},
            {"3780967", "enterprise shipping corporation"},
            {"3799977", "intelisys ltd."},
            {"3811852", "roper"},
            {"3819740", "hands for hunger"},
            {"3843201", "jared cyrus inc."},
            {"3851659", "perfec-tone"},
            {"3882415", "silkport capital"},
            {"3902700", "suretrader"},
            {"3958559", "tiamo resorts"},
            {"3971970", "famguard corporation ltd"},
            {"3997524", "the domestic tourist"},
            {"4002774", "ipbs limited"},
            {"4035341", "mangrove networks"},
            {"4118161", "okyanos cell therapy"},
            {"4143383", "unique vacations, ltd."},
            {"4265584", "sweet revenge"},
            {"4273402", "john w. mccardy, architect bahamas ltd."},
            {"4278733", "rosewood baha mar"},
            {"4283185", "tmc engineering ltd."},
            {"4415611", "southern air charter ltd."},
            {"4470204", "fgc services ltd."},
            {"4478177", "british american financial limited"},
            {"4478205", "brittany kyss"},
            {"4501321", "wildquest"},
            {"4550704", "new providence estate planners, ltd."},
            {"4563424", "seadra airport business centre"},
            {"4577345", "koninklijke drukkerij em. de jong bv."},
            {"4608384", "tnb marketing"},
            {"4610663", "sterling bahamas realty limited"},
            {"4636090", "van breugel's bistro & bar"},
            {"4643370", "ais financial group"},
            {"4649579", "ilashan apparel & handmade jewelry"},
            {"4655569", "architectural design ideas ltd."},
            {"4660725", "bahamas retina and eye care services"},
            {"4702014", "jokerseven gaming b.v."},
            {"4723717", "saffire marketing"},
            {"4737194", "elemental solutions caribbean"},
            {"4742968", "hg christie - bahamas real estate"},
            {"4782027", "akelius residential"},
            {"4821101", "the training authority"},
            {"4827357", "xscape lounge"},
            {"4854354", "renova media enterprises ltd."},
            {"4867799", "coffeerivals"},
            {"4870766", "sterling global financial"},
            {"4874051", "the organization for responsible governance"},
            {"4881661", "central bank of the bahamas"},
            {"4946283", "gibraltar securities company"},
            {"4964391", "bank of the bahamas limited"},
            {"4978261", "conduit global marketing"},
            {"4980430", "cbs bahamas ltd"},
            {"5010343", "the signman co. ltd."},
            {"5108045", "kpmg bahamas"},
            {"5120208", "nassau motor company limited"},
            {"5120311", "vision media bahamas"},
            {"5139997", "new provident"},
            {"5156724", "primo investment fund"},
            {"5178880", "lionfish marketing group"},
            {"5193025", "oldcastle building products (caribbean) ltd."},
            {"5272257", "a sure win"},
            {"5302370", "the central bank of the bahamas"},
            {"5353519", "shell bahamas limited"},
            {"5391433", "nuvu, llc"},
            {"5426408", "deltec bank and trust limited"},
            {"5450477", "our lucaya beach and golf resort"},
            {"5454920", "farfalla advisory partners, ltd."},
            {"5459451", "dreamchrono"},
            {"5464580", "karma design"},
            {"5466935", "fecima"},
            {"5518843", "mwwm ltd."},
            {"5543772", "pwc bahamas"},
            {"5586383", "lemongrass designs - teri monique handbags"},
            {"5594976", "g p i, limited."},
            {"5599992", "global nexus ltd."},
            {"5612338", "prospero group ltd"},
            {"5626723", "coldwell banker/ lightbourn realty"},
            {"5628211", "the bahamas chamber of commerce and employers' confederation"},
            {"5696381", "nai bahamas realty commercial"},
            {"5751605", "filiio digital marketing"},
            {"5803826", "baha mar"},
            {"5812377", "turquoise cay boutique hotel"},
            {"5841871", "morley realty ltd."},
            {"5895821", "aml foods limited"},
            {"5967300", "geluk capital management ltd"},
            {"5985270", "higgs & johnson"},
            {"6021079", "capital union bank"},
            {"6034486", "bamboo bar & grill"},
            {"6037593", "ben jamieson photography"},
            {"6053603", "bahamas supermarkets"},
            {"6193555", "atametrics"},
            {"6243794", "caribbean coastal services ltd."},
            {"6249315", "sky windows and doors"},
            {"6252032", "bahama cay"},
            {"6256071", "seaside real estate"},
            {"6265149", "bahamas central securities depository limited"},
            {"6270564", "cross & mosko real estate & development company"},
            {"6278667", "star group limited"},
            {"6309854", "pyxpay"},
            {"6316706", "bahamas hotel and tourism association"},
            {"6332400", "campbell shipping company ltd."},
            {"6350706", "home fabrics ltd."},
            {"6360016", "graham thompson"},
            {"6372775", "upower solutions"},
            {"6381462", "quantres"},
            {"6393487", "bahamas fast ferries ltd."},
            {"6435736", "eleuthera bahamas vacation villas"},
            {"6446314", "ship mate ltd."},
            {"6448150", "the bahamas electricity corporation"},
            {"6485332", "campbell shipping company ltd"},
            {"6493833", "british colonial development company (bcdc)"},
            {"6499316", "swiss america securities, ltd"},
            {"6520823", "kenneth's food store"},
            {"6525093", "oh! natural aromatherapy"},
            {"6594830", "bahamas telecommunications company ltd."},
            {"6603736", "lead luxury concierge bahamas"},
            {"6604723", "fusion graphics bahamas"},
            {"6719704", "grand hyatt baha mar"},
            {"6815432", "royal fidelity merchant bank & trust ltd."},
            {"6818570", "jlr consultants"},
            {"6818575", "glinton | sweeting | o'brien"},
            {"6821106", "thyme online ltd"},
            {"6878140", "excelsior worldwide ltd"},
            {"6878908", "island sweepers"},
            {"6899773", "bimini big game club resort & marina"},
            {"6964288", "harl taylor bag"},
            {"6976289", "mangotex"},
            {"6997118", "sms chartered accountants"},
            {"7008778", "pirate point marketing"},
            {"7017125", "project limestone"},
            {"7037807", "bahamas best real estate"},
            {"7042489", "tell me travels ltd."},
            {"7042619", "solid gaming ltd"},
            {"7066116", "the thibaud company"},
            {"7158784", "nassau airport development co."},
        };
        assert(values == expected);
    }
}

void test_SelectExecutorRepeatCall() {
    SelectExecutor executor(
        "/Users/dxm/work/SQLite/codecrafters-sqlite-cpp/companies.db",
        "SELECT id, name FROM companies WHERE country = 'niue'"
    );

    const std::vector<std::vector<std::string>> expected = {
        {"1539514", "rocket systems ltd"}
    };

    auto first = executor.GetSelectResult();
    auto second = executor.GetSelectResult();

    assert(first == expected);
    assert(second == expected);
}

int main() {
    // test_IndexScan();
    // test_ScantableByIndex();
    // test_SelectExecutor();
    test_SelectExecutorCountryCases();
    test_SelectExecutorRepeatCall();
}
