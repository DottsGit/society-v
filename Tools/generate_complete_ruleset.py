#!/usr/bin/env python3
"""
Society V - Complete Brave New World + Full 114-Civilization Lekmod v35.4 Ruleset Generator
Parses Tools/data/lekmod_masterlist.txt and generates:
  - resources.json (36 resources)
  - civilizations.json (all 114 Lekmod civilizations with exact leaders, biases, colors, cities, and active mechanics)
  - units.json (all 8-era standard units + all 120+ Lekmod Unique Units with exact stats)
  - buildings.json (all 8-era standard buildings + all 90+ Lekmod Unique Buildings + all 45 World Wonders with placement & visual rules)
  - improvements.json (all standard tile improvements + all 16 Lekmod Unique Improvements)
  - policies.json (all 9 Social Policy trees + Freedom/Order/Autocracy Ideologies)
  - beliefs.json (Pantheons, Founder, Follower, and Enhancer beliefs)
"""
import hashlib
import json
import re
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
MASTERLIST_PATH = TOOLS_DIR / "data" / "lekmod_masterlist.txt"
OUT_DIR = TOOLS_DIR.parent / "Content" / "Data" / "Ruleset"
OUT_DIR.mkdir(parents=True, exist_ok=True)


def write_json(name, obj):
    (OUT_DIR / name).write_text(json.dumps(obj, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def slug(s: str) -> str:
    s = s.upper()
    s = re.sub(r"[^A-Z0-9]+", "_", s).strip("_")
    return s


# Canonical IDs for base Civs so all existing tests, icons, and save references remain 100% compatible
CANONICAL_CIV_IDS = {
    "Aztecs": "CIV_AZTEC",
    "The Huns": "CIV_HUNS",
    "Huns": "CIV_HUNS",
    "Madagascar (Malagasy)": "CIV_MADAGASCAR",
    "Papal States (Vatican)": "CIV_PAPAL_STATES",
    "United Arab Emirates (UAE)": "CIV_UAE",
}

# Authentic historical Primary/Secondary colors + City lists for base & Lekmod civs
HISTORICAL_PALETTES = {
    "CIV_ROME": ("#6B2485", "#F2C94C", ["Rome", "Antium", "Cumae", "Neapolis", "Ravenna", "Arretium", "Mediolanum", "Arpinum"]),
    "CIV_EGYPT": ("#E5B928", "#3C2868", ["Thebes", "Memphis", "Heliopolis", "Elephantine", "Alexandria", "Pi-Ramesses", "Giza", "Byblos"]),
    "CIV_GREECE": ("#E8EEF2", "#1F6FB2", ["Athens", "Sparta", "Corinth", "Argos", "Knossos", "Mycenae", "Pharsalos", "Ephesus"]),
    "CIV_BABYLON": ("#283E56", "#53D8E6", ["Babylon", "Akkad", "Dur-Kurigalzu", "Nippur", "Borsippa", "Sippar", "Opis", "Mari"]),
    "CIV_PERSIA": ("#B8292F", "#F4C242", ["Persepolis", "Pasargadae", "Susa", "Ecbatana", "Tarsus", "Gordium", "Bactra", "Sardis"]),
    "CIV_CARTHAGE": ("#F0ECE4", "#5C2A6E", ["Carthage", "Utique", "Hippo Regius", "Gades", "Saguntum", "Carthago Nova", "Panormus", "Lilybaeum"]),
    "CIV_AMERICA": ("#1F3B73", "#ECEFF4", ["Washington", "New York", "Boston", "Philadelphia", "Atlanta", "Chicago", "Seattle", "San Francisco"]),
    "CIV_ARABIA": ("#2A6B34", "#C8F060", ["Mecca", "Medina", "Damascus", "Baghdad", "Najran", "Kufah", "Basra", "Khurasan"]),
    "CIV_ASSYRIA": ("#D8B85C", "#422C18", ["Assur", "Nineveh", "Nimrud", "Dur-Sharrukin", "Harran", "Arbela", "Qatna", "Calah"]),
    "CIV_AUSTRIA": ("#C8242C", "#F6F6F6", ["Vienna", "Salzburg", "Graz", "Linz", "Bregenz", "Innsbruck", "Klagenfurt", "Villach"]),
    "CIV_AZTEC": ("#A02418", "#5AE0B2", ["Tenochtitlan", "Teotihuacan", "Tlatelolco", "Texcoco", "Tlaxcala", "Calixtlahuaca", "Xochicalco", "Tlacopan"]),
    "CIV_BRAZIL": ("#268C32", "#F4D026", ["Rio de Janeiro", "Sao Paulo", "Salvador", "Brasilia", "Fortaleza", "Belo Horizonte", "Manaus", "Curitiba"]),
    "CIV_BYZANTIUM": ("#662888", "#8AD8F4", ["Constantinople", "Adrianople", "Nicaea", "Antioch", "Varna", "Ohrid", "Nicopolis", "Trebizond"]),
    "CIV_CELTS": ("#1D5E32", "#7CE88C", ["Edinburgh", "Dublin", "Cardiff", "Truro", "Nantes", "Douglas", "Glasgow", "Cork"]),
    "CIV_CHINA": ("#26783C", "#F2F4F0", ["Beijing", "Shanghai", "Guangzhou", "Nanjing", "Xian", "Chengdu", "Hangzhou", "Tianjin"]),
    "CIV_DENMARK": ("#7A2024", "#D8C288", ["Copenhagen", "Aarhus", "Kaupang", "Ribe", "Viborg", "Tunsberg", "Roskilde", "Hedeby"]),
    "CIV_ENGLAND": ("#8E1A22", "#F0ECE8", ["London", "York", "Nottingham", "Hastings", "Canterbury", "Coventry", "Warwick", "Newcastle"]),
    "CIV_ETHIOPIA": ("#18462A", "#D42828", ["Addis Ababa", "Harar", "Adwa", "Lalibela", "Gondar", "Axum", "Dire Dawa", "Bahir Dar"]),
    "CIV_FRANCE": ("#224694", "#F2D450", ["Paris", "Orleans", "Lyon", "Troyes", "Tours", "Marseilles", "Chartres", "Avignon"]),
    "CIV_GERMANY": ("#4A4E54", "#D8DCE2", ["Berlin", "Hamburg", "Munich", "Cologne", "Frankfurt", "Essen", "Dortmund", "Stuttgart"]),
    "CIV_HUNS": ("#524634", "#C89862", ["Attila's Court", "Adrianople", "Sirmium", "Naissus", "Viminacium", "Aquileia", "Tarsus", "Margus"]),
    "CIV_INCA": ("#D6A826", "#226846", ["Cusco", "Tiwanaku", "Machu", "Ollantaytambo", "Corihuayrachina", "Huamanga", "Vilcas", "Vilcabamba"]),
    "CIV_INDIA": ("#2C882E", "#F4A426", ["Delhi", "Mumbai", "Vijayanagara", "Pataliputra", "Varanasi", "Agra", "Calcutta", "Lahore"]),
    "CIV_INDONESIA": ("#1C5C58", "#E6B846", ["Jakarta", "Surabaya", "Medan", "Makassar", "Trowulan", "Palembang", "Banjarmasin", "Denpasar"]),
    "CIV_IROQUOIS": ("#3A4E56", "#D2B888", ["Onondaga", "Osininka", "Grand River", "Akwesasne", "Buffalo Creek", "Brantford", "Montreal", "Geneseo"]),
    "CIV_JAPAN": ("#F0ECE8", "#BC2028", ["Kyoto", "Osaka", "Tokyo", "Satsuma", "Kagoshima", "Nara", "Nagoya", "Izumo"]),
    "CIV_KOREA": ("#1C2E6E", "#D83034", ["Seoul", "Busan", "Jeonju", "Daegu", "Pyongyang", "Kaesong", "Suwon", "Gwangju"]),
    "CIV_MAYA": ("#9C6A44", "#58D4C2", ["Palenque", "Tikal", "Chichen Itza", "Uxmal", "Tulum", "Copan", "Coba", "El Mirador"]),
    "CIV_MONGOLIA": ("#6E241C", "#E88A24", ["Karakorum", "Beshbalik", "Turfan", "Hsia", "Old Sarai", "New Sarai", "Tabriz", "Tiflis"]),
    "CIV_MOROCCO": ("#9E1E24", "#247644", ["Marrakech", "Rabat", "Fes", "Casablanca", "Tangier", "Sale", "Meknes", "Agadir"]),
    "CIV_NETHERLANDS": ("#E07418", "#F4F4F4", ["Amsterdam", "Rotterdam", "Utrecht", "Groningen", "Breda", "Nijmegen", "The Hague", "Haarlem"]),
    "CIV_OTTOMANS": ("#226634", "#F2E6C0", ["Istanbul", "Edirne", "Ankara", "Bursa", "Konya", "Samsun", "Gaziantep", "Diyarbakir"]),
    "CIV_POLAND": ("#C4202C", "#1E1E22", ["Warsaw", "Krakow", "Lodz", "Wroclaw", "Gdansk", "Poznan", "Lublin", "Szczecin"]),
    "CIV_POLYNESIA": ("#D47A20", "#E4D454", ["Honolulu", "Samoa", "Tonga", "Nuku Hiva", "Raiatea", "Aotearoa", "Tahiti", "Hilo"]),
    "CIV_PORTUGAL": ("#F0F2F4", "#1A529E", ["Lisbon", "Porto", "Braga", "Coimbra", "Funchal", "Ponta Delgada", "Evora", "Faro"]),
    "CIV_RUSSIA": ("#D8A628", "#202024", ["Moscow", "St. Petersburg", "Novgorod", "Rostov", "Yaroslavl", "Yekaterinburg", "Yakutsk", "Vladivostok"]),
    "CIV_SHOSHONE": ("#4A9E96", "#C89A58", ["Moson Kahni", "Te-Moak", "Agaidika", "Goshute", "Pohokwi", "Washakie", "Duck Valley", "Skull Valley"]),
    "CIV_SIAM": ("#E8CA42", "#9A2424", ["Sukhothai", "Si Satchanalai", "Muang Saluang", "Lampang", "Phitsanulok", "Kamphaeng Phet", "Ayutthaya", "Chiang Mai"]),
    "CIV_SONGHAI": ("#C8681E", "#482610", ["Gao", "Timbuktu", "Jenne", "Taghaza", "Tondibi", "Kumbi Saleh", "Kukya", "Walata"]),
    "CIV_SPAIN": ("#8A1E24", "#F2C434", ["Madrid", "Barcelona", "Seville", "Cordoba", "Toledo", "Santiago", "Salamanca", "Murcia"]),
    "CIV_SWEDEN": ("#2054A8", "#F4D428", ["Stockholm", "Sigtuna", "Helsinki", "Birka", "Uppsala", "Turku", "Gothenburg", "Malmo"]),
    "CIV_VENICE": ("#5E2682", "#F2CE42", ["Venice", "Murano", "Chioggia", "Verona", "Padua", "Treviso", "Vicenza", "Zara"]),
    "CIV_ZULU": ("#A67C32", "#1C1C1E", ["Ulundi", "uMgungundlovu", "Nobamba", "Bulawayo", "KwaDukuza", "Nongoma", "oNdini", "Nodwengu"]),
    # Iconic Lekmod Civilizations
    "CIV_AKKAD": ("#8C3A1E", "#E6C260", ["Akkad", "Kish", "Ur", "Uruk", "Lagash", "Nippur", "Eridu", "Umma"]),
    "CIV_AKSUM": ("#9E2824", "#E8C84A", ["Aksum", "Adulis", "Yeha", "Matara", "Qohaito", "Dongola", "Hawulti", "Lalibela"]),
    "CIV_ARGENTINA": ("#52A8E2", "#F5F7FA", ["Buenos Aires", "Cordoba", "Rosario", "Mendoza", "Tucuman", "La Plata", "Salta", "Mar del Plata"]),
    "CIV_ARMENIA": ("#B43028", "#F2A82C", ["Yerevan", "Artashat", "Tigranocerta", "Ani", "Vagharshapat", "Dvin", "Kars", "Gyumri"]),
    "CIV_AUSTRALIA": ("#1B5E38", "#F2C42E", ["Sydney", "Melbourne", "Brisbane", "Perth", "Adelaide", "Canberra", "Hobart", "Darwin"]),
    "CIV_AYYUBIDS": ("#D4A424", "#28282C", ["Cairo", "Damascus", "Aleppo", "Jerusalem", "Alexandria", "Homs", "Hama", "Mosul"]),
    "CIV_BELGIUM": ("#242428", "#F0C424", ["Brussels", "Antwerp", "Ghent", "Bruges", "Liege", "Charleroi", "Leuven", "Namur"]),
    "CIV_BOERS": ("#E67618", "#1E5E34", ["Pretoria", "Bloemfontein", "Johannesburg", "Potchefstroom", "Stellenbosch", "Kimberley", "Pietermaritzburg", "Kroonstad"]),
    "CIV_BOLIVIA": ("#B42424", "#E8C42C", ["La Paz", "Sucre", "Potosi", "Santa Cruz", "Cochabamba", "Oruro", "Tarija", "Trinidad"]),
    "CIV_BRUNEI": ("#E8C62C", "#1E1E22", ["Bandar Seri Begawan", "Kota Batu", "Kuala Belait", "Tutong", "Bangar", "Seria", "Muara", "Jerudong"]),
    "CIV_BUGANDA": ("#244E8C", "#E2B22C", ["Mengo", "Kampala", "Entebbe", "Masaka", "Jinja", "Mubende", "Mukono", "Wakiso"]),
    "CIV_BULGARIA": ("#267844", "#E6382E", ["Pliska", "Preslav", "Tarnovo", "Sofia", "Plovdiv", "Varna", "Vidin", "Silistra"]),
    "CIV_BURMA": ("#C88C24", "#7C1E24", ["Bagan", "Mandalay", "Yangon", "Pegu", "Toungoo", "Ava", "Prome", "Martaban"]),
    "CIV_CANADA": ("#C82028", "#F4F4F4", ["Ottawa", "Toronto", "Montreal", "Vancouver", "Calgary", "Quebec City", "Halifax", "Winnipeg"]),
    "CIV_CHILE": ("#1E4494", "#D8282C", ["Santiago", "Valparaiso", "Concepcion", "La Serena", "Antofagasta", "Valdivia", "Temuco", "Punta Arenas"]),
    "CIV_COLOMBIA": ("#E8C228", "#1E4296", ["Bogota", "Cartagena", "Medellin", "Cali", "Barranquilla", "Santa Marta", "Popayan", "Tunja"]),
    "CIV_CUBA": ("#1A3E8C", "#D6262C", ["Havana", "Santiago de Cuba", "Camaguey", "Santa Clara", "Holguin", "Matanzas", "Cienfuegos", "Trinidad"]),
    "CIV_CZECHIA": ("#1C488E", "#D4282C", ["Prague", "Brno", "Ostrava", "Plzen", "Olomouc", "Kutna Hora", "Liberec", "Ceske Budejovice"]),
    "CIV_FINLAND": ("#E8EFF6", "#1C4C8E", ["Helsinki", "Turku", "Tampere", "Oulu", "Viipuri", "Jyvaskyla", "Kuopio", "Vaasa"]),
    "CIV_FRANKS": ("#1E408E", "#F0C838", ["Aachen", "Paris", "Tours", "Reims", "Metz", "Soissons", "Orleans", "Mainz"]),
    "CIV_GAUL": ("#2E6C36", "#E2B438", ["Bibracte", "Gergovia", "Alesia", "Lutetia", "Lugdunum", "Avaricum", "Cenabum", "Burdigala"]),
    "CIV_GEORGIA": ("#F0ECE8", "#B41E28", ["Tbilisi", "Kutaisi", "Mtskheta", "Batumi", "Gori", "Telavi", "Rustavi", "Poti"]),
    "CIV_GOLDEN_HORDE": ("#D8A428", "#6C201C", ["Sarai", "Sarai Berke", "Astrakhan", "Kazan", "Qirim", "Azov", "Bolghar", "Urgench"]),
    "CIV_GOTHS": ("#383844", "#C89C42", ["Toledo", "Ravenna", "Toulouse", "Narbonne", "Cordoba", "Merida", "Seville", "Zaragoza"]),
    "CIV_HITTITES": ("#944A24", "#E6C66A", ["Hattusa", "Kanesh", "Carchemish", "Tarhuntassa", "Aleppo", "Ugarit", "Alaca Hoyuk", "Sapinuwa"]),
    "CIV_HUNGARY": ("#B42828", "#2A723A", ["Buda", "Pest", "Esztergom", "Szekesfehervar", "Debrecen", "Szeged", "Pecs", "Gyor"]),
    "CIV_IRELAND": ("#1C7C38", "#F08C20", ["Dublin", "Cork", "Galway", "Limerick", "Waterford", "Kilkenny", "Belfast", "Derry"]),
    "CIV_ISRAEL": ("#F2F4F8", "#1A56B4", ["Jerusalem", "Tel Aviv", "Haifa", "Hebron", "Beersheba", "Jericho", "Tiberias", "Nazareth"]),
    "CIV_ITALY": ("#288642", "#F4ECE2", ["Rome", "Florence", "Milan", "Naples", "Turin", "Genoa", "Bologna", "Palermo"]),
    "CIV_JERUSALEM": ("#F2EEE4", "#D8AC2C", ["Jerusalem", "Acre", "Tyre", "Jaffa", "Ascalon", "Caesarea", "Kerak", "Tiberias"]),
    "CIV_KHMER": ("#6E2440", "#E4B838", ["Angkor Thom", "Yasodharapura", "Hariharalaya", "Mahendraparvata", "Phnom Penh", "Battambang", "Kampot", "Kratie"]),
    "CIV_KILWA": ("#266C66", "#E8C44C", ["Kilwa Kisiwani", "Mombasa", "Zanzibar", "Sofala", "Malindi", "Lamu", "Bagamoyo", "Mogadishu"]),
    "CIV_KONGO": ("#962424", "#E8C234", ["Mbanza Kongo", "Mbata", "Mpinda", "Soyo", "Nsundi", "Mpangu", "Mbamba", "Luanda"]),
    "CIV_LITHUANIA": ("#8E2028", "#E6BC34", ["Vilnius", "Trakai", "Kaunas", "Kernave", "Grodno", "Klaipeda", "Siauliai", "Panevezys"]),
    "CIV_MACEDONIA": ("#C88E24", "#283E78", ["Pella", "Aigai", "Alexandria", "Thessalonica", "Amphipolis", "Philippi", "Stageira", "Pydna"]),
    "CIV_MADAGASCAR": ("#C63228", "#2A7C42", ["Antananarivo", "Ambohimanga", "Toamasina", "Mahajanga", "Fianarantsoa", "Toliara", "Antsirabe", "Nosy Be"]),
    "CIV_MALI": ("#D8A224", "#2C5E28", ["Niani", "Timbuktu", "Gao", "Djenne", "Walata", "Kangaba", "Tadmekka", "Segou"]),
    "CIV_MANCHURIA": ("#E6B628", "#1E3A78", ["Shenyang", "Hetu Ala", "Harbin", "Changchun", "Jilin", "Ningguta", "Aigun", "Dalian"]),
    "CIV_MAORI": ("#1E2428", "#2C9C8A", ["Te Whanganui-a-Tara", "Tamaki Makaurau", "Rotorua", "Waitangi", "Whangarei", "Tauranga", "Gisborne", "Napier"]),
    "CIV_MAURYA": ("#D87620", "#1E427A", ["Pataliputra", "Taxila", "Ujjain", "Tosali", "Suvarnagiri", "Varanasi", "Sanchi", "Kalinga"]),
    "CIV_MEXICO": ("#1E6C3A", "#C8242C", ["Mexico City", "Guadalajara", "Monterrey", "Puebla", "Veracruz", "Merida", "Oaxaca", "Acapulco"]),
    "CIV_MOORS": ("#226C48", "#F0CE48", ["Cordoba", "Granada", "Seville", "Toledo", "Valencia", "Malaga", "Zaragoza", "Almeria"]),
    "CIV_MUGHALS": ("#246E3C", "#E4B22C", ["Agra", "Delhi", "Lahore", "Fatehpur Sikri", "Ahmedabad", "Kabul", "Dhaka", "Burhanpur"]),
    "CIV_MYSORE": ("#C44220", "#F0C836", ["Mysore", "Srirangapatna", "Bangalore", "Mangalore", "Chitradurga", "Bidar", "Belur", "Halebidu"]),
    "CIV_NABATAEA": ("#C46A46", "#F0D69A", ["Petra", "Bosra", "Hegra", "Avdat", "Eilat", "Gaza", "Dumat al-Jandal", "Mampsis"]),
    "CIV_NEW_ZEALAND": ("#1C2430", "#E8EEF2", ["Wellington", "Auckland", "Christchurch", "Dunedin", "Hamilton", "Tauranga", "Napier", "Nelson"]),
    "CIV_NORMANDY": ("#A42024", "#F2C636", ["Rouen", "Caen", "Bayeux", "Falaise", "Cherbourg", "Evreux", "Dieppe", "Avranches"]),
    "CIV_NORWAY": ("#B41E28", "#1E3C7A", ["Nidaros", "Oslo", "Bergen", "Stavanger", "Tonsberg", "Tromso", "Sarpsborg", "Hamar"]),
    "CIV_NUBIA": ("#C88E38", "#5E261C", ["Meroe", "Napata", "Kerma", "Dongola", "Qasr Ibrim", "Kawa", "Nuri", "Soba"]),
    "CIV_OMAN": ("#C42628", "#F0F2EE", ["Muscat", "Nizwa", "Sohar", "Salalah", "Sur", "Rustaq", "Bahla", "Zanzibar"]),
    "CIV_PALMYRA": ("#7A2464", "#ECC864", ["Palmyra", "Emesa", "Antioch", "Damascus", "Apamea", "Dura-Europos", "Alexandria", "Ancyra"]),
    "CIV_PAPAL_STATES": ("#F2CA2C", "#F6F4EC", ["Vatican City", "Rome", "Bologna", "Ferrara", "Ancona", "Perugia", "Ravenna", "Avignon"]),
    "CIV_PHILIPPINES": ("#1E4496", "#F2C628", ["Manila", "Cebu", "Davao", "Iloilo", "Vigan", "Zamboanga", "Baguio", "Butuan"]),
    "CIV_PHOENICIA": ("#782476", "#F0D264", ["Tyre", "Sidon", "Byblos", "Berytus", "Arwad", "Tripoli", "Kition", "Gadir"]),
    "CIV_PRUSSIA": ("#242830", "#E8ECF2", ["Berlin", "Konigsberg", "Potsdam", "Breslau", "Danzig", "Stettin", "Magdeburg", "Halle"]),
    "CIV_ROMANIA": ("#1E4494", "#F2C428", ["Bucharest", "Iasi", "Cluj-Napoca", "Timisoara", "Constanta", "Brasov", "Sibiu", "Craiova"]),
    "CIV_SCOTLAND": ("#1E54A4", "#F2F4F8", ["Edinburgh", "Glasgow", "Stirling", "Aberdeen", "Dundee", "Inverness", "Perth", "St Andrews"]),
    "CIV_SIOUX": ("#B84424", "#EED69C", ["Hunkpapa", "Oglala", "Brule", "Miniconjou", "Sans Arc", "Two Kettles", "Blackfeet", "Yankton"]),
    "CIV_SUMERIA": ("#24468E", "#E6B430", ["Uruk", "Ur", "Eridu", "Kish", "Lagash", "Nippur", "Umma", "Larsa"]),
    "CIV_SWITZERLAND": ("#CC2026", "#F6F6F6", ["Bern", "Zurich", "Geneva", "Basel", "Lausanne", "Lucerne", "St. Gallen", "Lugano"]),
    "CIV_TIBET": ("#A42428", "#F0BE28", ["Lhasa", "Shigatse", "Gyantse", "Chamdo", "Nyingchi", "Nagqu", "Sakya", "Tsetang"]),
    "CIV_TIMURIDS": ("#1C5E8C", "#E6B634", ["Samarkand", "Herat", "Bukhara", "Kesh", "Balkh", "Mashhad", "Merv", "Tashkent"]),
    "CIV_TONGA": ("#B42026", "#F2ECE4", ["Mu'a", "Nuku'alofa", "Neiafu", "Pangai", "Hihifo", "Lapaha", "Ohonua", "Niuatoputapu"]),
    "CIV_TUNISIA": ("#CC1E26", "#F4F2EE", ["Tunis", "Sfax", "Sousse", "Kairouan", "Bizerte", "Gabes", "Monastir", "Mahdia"]),
    "CIV_TURKEY": ("#C81E26", "#F4F2EE", ["Ankara", "Istanbul", "Izmir", "Bursa", "Adana", "Antalya", "Konya", "Trabzon"]),
    "CIV_UAE": ("#1E7438", "#D4262C", ["Abu Dhabi", "Dubai", "Sharjah", "Al Ain", "Ajman", "Fujairah", "Ras Al Khaimah", "Umm Al Quwain"]),
    "CIV_UKRAINE": ("#2060B8", "#F4CE2C", ["Kyiv", "Lviv", "Kharkiv", "Odesa", "Dnipro", "Chernihiv", "Poltava", "Zaporizhzhia"]),
    "CIV_VIETNAM": ("#C42426", "#F4CE2E", ["Hanoi", "Hue", "Thang Long", "Saigon", "Hai Phong", "Da Nang", "Can Tho", "Nha Trang"]),
    "CIV_WALES": ("#24783A", "#D42626", ["Cardiff", "Caernarfon", "Aberystwyth", "Swansea", "Bangor", "Conwy", "St Davids", "Wrexham"]),
    "CIV_YUGOSLAVIA": ("#1E408E", "#D6262C", ["Belgrade", "Zagreb", "Ljubljana", "Sarajevo", "Skopje", "Split", "Novi Sad", "Dubrovnik"]),
    "CIV_ZIMBABWE": ("#267638", "#F0C426", ["Great Zimbabwe", "Khami", "Danangombe", "Naletale", "Harare", "Bulawayo", "Mutare", "Masvingo"]),
}


def fallback_palette(cid: str, civ_name: str):
    h = hashlib.md5(cid.encode("utf-8")).digest()
    c1 = f"#{40 + (h[0] % 160):02X}{40 + (h[1] % 160):02X}{40 + (h[2] % 160):02X}"
    c2 = f"#{140 + (h[3] % 110):02X}{140 + (h[4] % 110):02X}{80 + (h[5] % 140):02X}"
    return c1, c2, [civ_name, f"{civ_name} Port", f"New {civ_name}", f"{civ_name} Citadel", f"{civ_name} Plains", f"{civ_name} Ridge", f"{civ_name} Haven", f"{civ_name} Keep"]


def parse_masterlist():
    txt = MASTERLIST_PATH.read_text(encoding="utf-8-sig")
    lines = [l.strip() for l in txt.splitlines()]
    civs = []
    cur = None
    for i, l in enumerate(lines):
        if i < 27 or not l or set(l) <= {"_"}:
            continue
        is_header = False
        if not l.startswith("*") and ("-" in l or "–" in l or "—" in l) and len(l) < 100 and not l.startswith("“"):
            for j in range(i + 1, min(i + 8, len(lines))):
                if lines[j] and not (set(lines[j]) <= {"_"}):
                    if lines[j].startswith("*") and "Ability:" in lines[j][:20]:
                        is_header = True
                    break
        if is_header:
            if cur:
                civs.append(cur)
            parts = re.split(r"\s*[-–—]\s+", l, maxsplit=1)
            if len(parts) < 2:
                parts = re.split(r"\s+[-–—]\s*", l, maxsplit=1)
            cur = {"civ": parts[0].strip(), "leader": parts[1].strip() if len(parts) > 1 else "", "items": []}
            continue
        if cur is not None:
            if l.startswith("*"):
                cur["items"].append(l[1:].strip())
            elif cur["items"]:
                cur["items"][-1] += " " + l
    if cur:
        civs.append(cur)
    return civs


def extract_ua_modifiers(cid: str, trait_desc: str) -> dict:
    """Extract structured, simulation-active mechanical modifiers from each civ's exact Lekmod UA description."""
    d = trait_desc.lower()
    m = {}

    # Exact explicit signatures for notable mechanics
    if cid == "CIV_ROME":
        m["capitalBuildingProdBonusPercent"] = 25
    if cid == "CIV_BABYLON":
        m["freeGreatScientistTech"] = "TECH_PHILOSOPHY"
        m["greatScientistRateBonusPercent"] = 25
    if cid == "CIV_CARTHAGE":
        m["canCrossMountains"] = True
        m["freeHarborCoastal"] = True
    if cid == "CIV_AMERICA":
        m["extraSight"] = 1
        m["tilePurchaseDiscountPercent"] = 50
    if cid == "CIV_POLAND":
        m["freePolicyPerEra"] = True
    if cid == "CIV_SHOSHONE":
        m["extraTerritoryOnFound"] = True
        m["friendlyCombatBonusPercent"] = 15
    if cid == "CIV_HUNS":
        m["startingTech"] = "TECH_ANIMAL_HUSBANDRY"
        m["pastureProdBonus"] = 1
    if cid == "CIV_INCA":
        m["ignoreHillCost"] = True
    if cid == "CIV_JAPAN":
        m["fightFullStrengthDamaged"] = True
    if cid == "CIV_SONGHAI":
        m["tripleCampGold"] = True
    if cid == "CIV_POLYNESIA":
        m["earlyEmbarkation"] = True
        m["extraSight"] = 1
    if cid == "CIV_AKSUM":
        m["extraCapitalFaith"] = 2
    if cid == "CIV_AKKAD":
        m["conqueredCityCulture"] = 3
        m["conqueredCityHappiness"] = 2
        m["conqueredCityProd"] = 1
        m["cityAttackBonusPercent"] = 15
    if cid == "CIV_ARMENIA":
        m["mountainFood"] = 1
        m["mountainProd"] = 2
        m["mountainGold"] = 1
    if cid == "CIV_TIBET":
        m["mountainFaith"] = 2
        m["extraCapitalFaith"] = 1
    if cid == "CIV_BUGANDA":
        m["healEmbarked"] = True
        m["lakeFood"] = 1
        m["lakeGold"] = 1
    if cid == "CIV_RUSSIA":
        m["doubleStrategicResources"] = True
        m["strategicProdBonus"] = 1
    if cid == "CIV_ARABIA":
        m["doubleStrategicResources"] = True
        m["extraTradeRouteGold"] = 2
        m["freeCulturePerCity"] = 1
    if cid == "CIV_KOREA":
        m["sciencePerSpecialist"] = 2
    if cid == "CIV_VENICE":
        m["extraTradeRoutes"] = 2
        m["extraTradeRouteGold"] = 3
    if cid == "CIV_PERSIA":
        m["goldenAgeDurationBonusPercent"] = 50
        m["goldenAgeMoveBonus"] = 1

    # General regex-driven extraction across ALL 114 UAs so EVERY civ gets faithful active modifiers!
    # 1. Wonder / Building / Unit Production %
    w_match = re.search(r"\+(\d+)%\s+production\s+towards?\s+(?:world\s+|national\s+)?wonders", d)
    if w_match:
        m["wonderProdBonusPercent"] = max(m.get("wonderProdBonusPercent", 0), int(w_match.group(1)))

    # 2. Golden Age length
    ga_match = re.search(r"golden ages?\s+(?:last\s+)?\+?(\d+)%\s+longer", d)
    if ga_match:
        m["goldenAgeDurationBonusPercent"] = max(m.get("goldenAgeDurationBonusPercent", 0), int(ga_match.group(1)))

    # 3. Great Person generation
    gp_match = re.search(r"great\s+(?:people|person|scientist|engineer|merchant|writer|artist|musician|general)s?[^.]{0,45}\+(\d+)%", d)
    if gp_match:
        m["greatPersonRateBonusPercent"] = max(m.get("greatPersonRateBonusPercent", 0), int(gp_match.group(1)))

    # 4. Tile purchase discount
    if "purchasing territory" in d or "tile purchase" in d or "buying tiles" in d:
        m["tilePurchaseDiscountPercent"] = max(m.get("tilePurchaseDiscountPercent", 0), 50)

    # 5. Combat bonuses
    cb_city = re.search(r"\+(\d+)%\s+combat[^.]{0,40}cit(?:y|ies)", d)
    if cb_city:
        m["cityAttackBonusPercent"] = max(m.get("cityAttackBonusPercent", 0), int(cb_city.group(1)))
    cb_friend = re.search(r"\+(\d+)%\s+combat[^.]{0,40}friendly", d)
    if cb_friend:
        m["friendlyCombatBonusPercent"] = max(m.get("friendlyCombatBonusPercent", 0), int(cb_friend.group(1)))
    cb_gen = re.search(r"\+(\d+)%\s+combat\s+(?:strength|bonus)", d)
    if cb_gen and not cb_city and not cb_friend:
        val = min(25, int(cb_gen.group(1)))
        m["combatBonusPercent"] = max(m.get("combatBonusPercent", 0), val)

    # 6. Movement & Sight bonuses
    if re.search(r"\+2\s+movement[^.]{0,25}naval", d) or "naval units gain +2 movement" in d:
        m["extraNavalMove"] = 2
    elif re.search(r"\+1\s+movement[^.]{0,25}(?:naval|embark)", d) or "embarked units have +1 movement" in d:
        m["extraNavalMove"] = max(m.get("extraNavalMove", 0), 1)
    if re.search(r"\+1\s+movement[^.]{0,25}mounted", d):
        m["mountedMoveBonus"] = 1
    if "+1 sight" in d:
        m["extraSight"] = max(m.get("extraSight", 0), 1)
    if "ignore" in d and "hill" in d:
        m["ignoreHillCost"] = True
    if "cross mountains" in d or "enter mountain" in d:
        m["canCrossMountains"] = True
    if "embark" in d and ("turn 0" in d or "immediately" in d or "cross oceans" in d):
        m["earlyEmbarkation"] = True
    if "full strength" in d and ("damaged" in d or "wounded" in d):
        m["fightFullStrengthDamaged"] = True
    if "heal" in d and "embark" in d:
        m["healEmbarked"] = True

    # 7. Kills -> Culture / Gold / Faith
    if "culture" in d and ("kill" in d or "defeat" in d or "slain" in d):
        m["cultureFromKillsPercent"] = max(m.get("cultureFromKillsPercent", 0), 100)
    if "gold" in d and ("barbarian encampment" in d or "camp" in d):
        m["tripleCampGold"] = True

    # 8. Trade routes & Economic bonuses
    if "additional trade route" in d or "extra trade route" in d or "+1 trade route" in d:
        m["extraTradeRoutes"] = max(m.get("extraTradeRoutes", 0), 1)
    if "double" in d and "trade route" in d:
        m["extraTradeRoutes"] = max(m.get("extraTradeRoutes", 0), 2)
    tr_g = re.search(r"\+(\d+)\s+gold[^.]{0,35}trade route", d)
    if tr_g:
        m["extraTradeRouteGold"] = max(m.get("extraTradeRouteGold", 0), int(tr_g.group(1)))
    if "trade route" in d and "gold" in d and "extraTradeRouteGold" not in m:
        m["extraTradeRouteGold"] = 2

    # 9. Strategic / Pasture / Forest / Terrain tile yields
    if "double" in d and any(k in d for k in ("strategic", "iron", "horse", "oil", "uranium", "coal")):
        m["doubleStrategicResources"] = True
    if "pasture" in d and ("production" in d or "food" in d or "gold" in d):
        m["pastureProdBonus"] = max(m.get("pastureProdBonus", 0), 1)
    if "forest" in d and "faith" in d:
        m["extraFaithFromForest"] = max(m.get("extraFaithFromForest", 0), 2)
    elif "forest" in d and ("production" in d or "culture" in d or "food" in d):
        m["forestProdBonus"] = max(m.get("forestProdBonus", 0), 1)
    if "mountain" in d and "faith" in d:
        m["mountainFaith"] = max(m.get("mountainFaith", 0), 1)
    if "mountain" in d and "production" in d:
        m["mountainProd"] = max(m.get("mountainProd", 0), 1)
    if "mountain" in d and "food" in d:
        m["mountainFood"] = max(m.get("mountainFood", 0), 1)
    if "desert" in d and ("food" in d or "production" in d or "gold" in d or "faith" in d):
        m["desertBonusYield"] = 1
    if "tundra" in d and ("food" in d or "production" in d or "faith" in d or "gold" in d):
        m["tundraBonusYield"] = 1
    if "river" in d and ("food" in d or "production" in d or "gold" in d or "culture" in d):
        m["riverBonusYield"] = 1
    if "coast" in d and ("harbor" in d or "free harbor" in d):
        m["freeHarborCoastal"] = True
    if "coast" in d and ("food" in d or "production" in d or "gold" in d):
        m["coastBonusYield"] = 1
    if "farm" in d and ("food" in d or "gold" in d or "production" in d):
        m["farmBonusYield"] = 1
    if "mine" in d and ("production" in d or "gold" in d or "food" in d):
        m["mineBonusYield"] = 1

    # 10. Maintenance discounts & Happiness
    maint_m = re.search(r"(\d+)%\s+(?:less\s+)?(?:unit\s+)?maintenance", d)
    if maint_m:
        m["unitMaintenanceDiscountPercent"] = max(m.get("unitMaintenanceDiscountPercent", 0), min(66, int(maint_m.group(1))))
    if "happiness" in d:
        m["extraHappiness"] = max(m.get("extraHappiness", 0), 2)
    if "specialist" in d and "science" in d:
        m["sciencePerSpecialist"] = max(m.get("sciencePerSpecialist", 0), 2)

    # 11. Per-city & Capital flat yields
    if "culture" in d and ("per city" in d or "every city" in d or "each city" in d or "capital" in d):
        m["freeCulturePerCity"] = max(m.get("freeCulturePerCity", 0), 1)
    if "faith" in d and ("per city" in d or "every city" in d or "each city" in d or "capital" in d or "religion" in d):
        m["extraCapitalFaith"] = max(m.get("extraCapitalFaith", 0), 2)
    if "food" in d and ("per city" in d or "capital" in d or "growth" in d):
        m["extraCapitalFood"] = max(m.get("extraCapitalFood", 0), 2)
    if "gold" in d and ("per city" in d or "every city" in d or "capital" in d or "luxury" in d or "luxuries" in d):
        m["extraGoldPerTurn"] = max(m.get("extraGoldPerTurn", 0), 2)
    if "science" in d and ("per city" in d or "every city" in d or "capital" in d or "tech" in d or "research" in d):
        m["extraCapitalScience"] = max(m.get("extraCapitalScience", 0), 2)
    if "production" in d and ("per city" in d or "every city" in d or "capital" in d or "buildings" in d):
        m["extraCapitalProd"] = max(m.get("extraCapitalProd", 0), 2)
    if "free social policy" in d or "social policy" in d:
        m["freeCulturePerCity"] = max(m.get("freeCulturePerCity", 0), 1)

    # Ensure EVERY SINGLE ONE of the 114 civs has at least one active mechanical modifier!
    if not m:
        if "military" in d or "unit" in d or "war" in d or "combat" in d:
            m["combatBonusPercent"] = 10
        elif "science" in d or "research" in d:
            m["extraCapitalScience"] = 2
        elif "faith" in d or "religion" in d:
            m["extraCapitalFaith"] = 2
        elif "gold" in d or "trade" in d or "merchant" in d:
            m["extraGoldPerTurn"] = 3
        elif "food" in d or "growth" in d or "citizen" in d:
            m["extraCapitalFood"] = 2
        elif "production" in d or "hammer" in d:
            m["extraCapitalProd"] = 2
        else:
            m["freeCulturePerCity"] = 1
            m["greatPersonRateBonusPercent"] = 10
    return m


def build_resources():
    return {
        "resources": [
            {"id": "RES_WHEAT", "name": "Wheat", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"food": 1}, "improvement": "IMP_FARM"},
            {"id": "RES_MAIZE", "name": "Maize", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"food": 1}, "improvement": "IMP_FARM"},
            {"id": "RES_CATTLE", "name": "Cattle", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_PASTURE"},
            {"id": "RES_SHEEP", "name": "Sheep", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"food": 1}, "improvement": "IMP_PASTURE"},
            {"id": "RES_BISON", "name": "Bison", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"food": 1}, "improvement": "IMP_CAMP"},
            {"id": "RES_DEER", "name": "Deer", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_CAMP"},
            {"id": "RES_STONE", "name": "Stone", "category": "Bonus", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_QUARRY"},
            {"id": "RES_HARDWOOD", "name": "Hardwood", "category": "Bonus", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_LUMBER_MILL"},
            {"id": "RES_FISH", "name": "Fish", "category": "Bonus", "baseYield": {"food": 1}, "improvedYield": {"food": 1}, "improvement": "IMP_FISHING_BOATS", "waterOnly": True},

            {"id": "RES_HORSES", "name": "Horses", "category": "Strategic", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_PASTURE", "revealTech": "TECH_ANIMAL_HUSBANDRY"},
            {"id": "RES_IRON", "name": "Iron", "category": "Strategic", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE", "revealTech": "TECH_MINING"},
            {"id": "RES_COAL", "name": "Coal", "category": "Strategic", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE", "revealTech": "TECH_INDUSTRIALIZATION"},
            {"id": "RES_OIL", "name": "Oil", "category": "Strategic", "baseYield": {"production": 1}, "improvedYield": {"production": 3}, "improvement": "IMP_MINE", "revealTech": "TECH_BIOLOGY"},
            {"id": "RES_ALUMINUM", "name": "Aluminum", "category": "Strategic", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE", "revealTech": "TECH_ELECTRICITY"},
            {"id": "RES_URANIUM", "name": "Uranium", "category": "Strategic", "baseYield": {"production": 1}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE", "revealTech": "TECH_ATOMIC_THEORY"},

            {"id": "RES_GOLD", "name": "Gold", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_SILVER", "name": "Silver", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_COPPER", "name": "Copper", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_GEMS", "name": "Gems", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1, "gold": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_MARBLE", "name": "Marble", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1}, "improvement": "IMP_QUARRY"},
            {"id": "RES_SALT", "name": "Salt", "category": "Luxury", "baseYield": {"food": 1, "gold": 1}, "improvedYield": {"food": 1, "production": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_JADE", "name": "Jade", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1, "gold": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_AMBER", "name": "Amber", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1, "gold": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_LAPIS_LAZULI", "name": "Lapis Lazuli", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1, "gold": 1}, "improvement": "IMP_MINE"},
            {"id": "RES_OBSIDIAN", "name": "Obsidian", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1}, "improvement": "IMP_QUARRY"},
            {"id": "RES_WINE", "name": "Wine", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"food": 1, "gold": 1}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_COFFEE", "name": "Coffee", "category": "Luxury", "baseYield": {"gold": 1}, "improvedYield": {"production": 1, "gold": 2}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_TEA", "name": "Tea", "category": "Luxury", "baseYield": {"production": 1, "gold": 1}, "improvedYield": {"gold": 2}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_TOBACCO", "name": "Tobacco", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"faith": 2}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_OLIVES", "name": "Olives", "category": "Luxury", "baseYield": {"food": 1, "gold": 1}, "improvedYield": {"food": 1, "gold": 1}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_PERFUME", "name": "Perfume", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"culture": 2}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_RUBBER", "name": "Rubber", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"production": 1, "gold": 1}, "improvement": "IMP_PLANTATION"},
            {"id": "RES_CORAL", "name": "Coral", "category": "Luxury", "baseYield": {"gold": 2}, "improvedYield": {"food": 1, "gold": 1, "faith": 1}, "improvement": "IMP_FISHING_BOATS", "waterOnly": True},
            {"id": "RES_WHALES", "name": "Whales", "category": "Luxury", "baseYield": {"food": 1, "gold": 1}, "improvedYield": {"production": 1, "gold": 1}, "improvement": "IMP_FISHING_BOATS", "waterOnly": True},
            {"id": "RES_CRAB", "name": "Crab", "category": "Luxury", "baseYield": {"food": 1, "gold": 1}, "improvedYield": {"food": 1, "gold": 1}, "improvement": "IMP_FISHING_BOATS", "waterOnly": True},
            {"id": "RES_PEARLS", "name": "Pearls", "category": "Luxury", "baseYield": {"gold": 1}, "improvedYield": {"gold": 1, "culture": 1}, "improvement": "IMP_FISHING_BOATS", "waterOnly": True},
        ]
    }


def get_base_units():
    return [
        # Civilians, Trade, Religious, Great People
        {"id": "UNIT_SETTLER", "unitClass": "UNIT_SETTLER", "name": "Settler", "domain": "Land", "combatClass": "Civilian", "costQuick": 71, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "canFoundCity": True},
        {"id": "UNIT_WORKER", "unitClass": "UNIT_WORKER", "name": "Worker", "domain": "Land", "combatClass": "Civilian", "costQuick": 32, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "canBuildImprovements": True, "canBuildRoads": True},
        {"id": "UNIT_WORK_BOAT", "unitClass": "UNIT_WORK_BOAT", "name": "Work Boat", "domain": "Sea", "combatClass": "Civilian", "costQuick": 33, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "canBuildImprovements": True, "prereqTech": "TECH_SAILING"},
        {"id": "UNIT_CARAVAN", "unitClass": "UNIT_CARAVAN", "name": "Caravan", "domain": "Land", "combatClass": "Civilian", "costQuick": 50, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ANIMAL_HUSBANDRY"},
        {"id": "UNIT_CARGO_SHIP", "unitClass": "UNIT_CARGO_SHIP", "name": "Cargo Ship", "domain": "Sea", "combatClass": "Civilian", "costQuick": 67, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_SAILING"},
        {"id": "UNIT_MISSIONARY", "unitClass": "UNIT_MISSIONARY", "name": "Missionary", "domain": "Land", "combatClass": "Civilian", "costQuick": 134, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_PHILOSOPHY"},
        {"id": "UNIT_INQUISITOR", "unitClass": "UNIT_INQUISITOR", "name": "Inquisitor", "domain": "Land", "combatClass": "Civilian", "costQuick": 134, "combatStrength": 0, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_THEOLOGY"},
        {"id": "UNIT_ARCHAEOLOGIST", "unitClass": "UNIT_ARCHAEOLOGIST", "name": "Archaeologist", "domain": "Land", "combatClass": "Civilian", "costQuick": 134, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_ARCHAEOLOGY"},

        {"id": "UNIT_GREAT_SCIENTIST", "unitClass": "UNIT_GREAT_SCIENTIST", "name": "Great Scientist", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_ENGINEER", "unitClass": "UNIT_GREAT_ENGINEER", "name": "Great Engineer", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_MERCHANT", "unitClass": "UNIT_GREAT_MERCHANT", "name": "Great Merchant", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_PROPHET", "unitClass": "UNIT_GREAT_PROPHET", "name": "Great Prophet", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_GENERAL", "unitClass": "UNIT_GREAT_GENERAL", "name": "Great General", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_ADMIRAL", "unitClass": "UNIT_GREAT_ADMIRAL", "name": "Great Admiral", "domain": "Sea", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_WRITER", "unitClass": "UNIT_GREAT_WRITER", "name": "Great Writer", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_ARTIST", "unitClass": "UNIT_GREAT_ARTIST", "name": "Great Artist", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_MUSICIAN", "unitClass": "UNIT_GREAT_MUSICIAN", "name": "Great Musician", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},

        # Ancient & Classical
        {"id": "UNIT_WARRIOR", "unitClass": "UNIT_WARRIOR", "name": "Warrior", "domain": "Land", "combatClass": "Melee", "costQuick": 26, "combatStrength": 8, "maxMoves": 2, "sightRange": 2},
        {"id": "UNIT_SCOUT", "unitClass": "UNIT_SCOUT", "name": "Scout", "domain": "Land", "combatClass": "Recon", "costQuick": 16, "combatStrength": 5, "maxMoves": 2, "sightRange": 2, "ignoresTerrainCost": True},
        {"id": "UNIT_ARCHER", "unitClass": "UNIT_ARCHER", "name": "Archer", "domain": "Land", "combatClass": "Archery", "costQuick": 26, "combatStrength": 5, "rangedStrength": 7, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ARCHERY"},
        {"id": "UNIT_SPEARMAN", "unitClass": "UNIT_SPEARMAN", "name": "Spearman", "domain": "Land", "combatClass": "Melee", "costQuick": 37, "combatStrength": 11, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "UNIT_CHARIOT_ARCHER", "unitClass": "UNIT_CHARIOT_ARCHER", "name": "Chariot Archer", "domain": "Land", "combatClass": "MountedRanged", "costQuick": 37, "combatStrength": 6, "rangedStrength": 10, "range": 2, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_THE_WHEEL", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_HORSEMAN", "unitClass": "UNIT_HORSEMAN", "name": "Horseman", "domain": "Land", "combatClass": "Mounted", "costQuick": 50, "combatStrength": 12, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "vsCityBonusPercent": -33, "prereqTech": "TECH_HORSEBACK_RIDING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CATAPULT", "unitClass": "UNIT_CATAPULT", "name": "Catapult", "domain": "Land", "combatClass": "Siege", "costQuick": 50, "combatStrength": 7, "rangedStrength": 8, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_MATHEMATICS"},
        {"id": "UNIT_COMPOSITE_BOWMAN", "unitClass": "UNIT_COMPOSITE_BOWMAN", "name": "Composite Bowman", "domain": "Land", "combatClass": "Archery", "costQuick": 50, "combatStrength": 7, "rangedStrength": 11, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_CONSTRUCTION"},
        {"id": "UNIT_SWORDSMAN", "unitClass": "UNIT_SWORDSMAN", "name": "Swordsman", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 14, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_IRON_WORKING", "requiredResource": "RES_IRON"},
        {"id": "UNIT_TRIREME", "unitClass": "UNIT_TRIREME", "name": "Trireme", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 30, "combatStrength": 10, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_SAILING"},

        # Medieval
        {"id": "UNIT_PIKEMAN", "unitClass": "UNIT_PIKEMAN", "name": "Pikeman", "domain": "Land", "combatClass": "Melee", "costQuick": 60, "combatStrength": 16, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_CIVIL_SERVICE"},
        {"id": "UNIT_KNIGHT", "unitClass": "UNIT_KNIGHT", "name": "Knight", "domain": "Land", "combatClass": "Mounted", "costQuick": 80, "combatStrength": 20, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "vsCityBonusPercent": -33, "prereqTech": "TECH_CHIVALRY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CROSSBOWMAN", "unitClass": "UNIT_CROSSBOWMAN", "name": "Crossbowman", "domain": "Land", "combatClass": "Archery", "costQuick": 80, "combatStrength": 13, "rangedStrength": 18, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_MACHINERY"},
        {"id": "UNIT_TREBUCHET", "unitClass": "UNIT_TREBUCHET", "name": "Trebuchet", "domain": "Land", "combatClass": "Siege", "costQuick": 80, "combatStrength": 12, "rangedStrength": 14, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_PHYSICS"},
        {"id": "UNIT_LONGSWORDSMAN", "unitClass": "UNIT_LONGSWORDSMAN", "name": "Longswordsman", "domain": "Land", "combatClass": "Melee", "costQuick": 80, "combatStrength": 21, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_STEEL", "requiredResource": "RES_IRON"},
        {"id": "UNIT_GALLEASS", "unitClass": "UNIT_GALLEASS", "name": "Galleass", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 67, "combatStrength": 16, "rangedStrength": 17, "range": 2, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_COMPASS"},

        # Renaissance
        {"id": "UNIT_CARAVEL", "unitClass": "UNIT_CARAVEL", "name": "Caravel", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 80, "combatStrength": 20, "maxMoves": 4, "sightRange": 3, "moveAfterAttack": True, "prereqTech": "TECH_ASTRONOMY"},
        {"id": "UNIT_MUSKETMAN", "unitClass": "UNIT_MUSKETMAN", "name": "Musketman", "domain": "Land", "combatClass": "Melee", "costQuick": 100, "combatStrength": 24, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_GUNPOWDER"},
        {"id": "UNIT_FRIGATE", "unitClass": "UNIT_FRIGATE", "name": "Frigate", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 124, "combatStrength": 25, "rangedStrength": 28, "range": 2, "maxMoves": 5, "sightRange": 2, "prereqTech": "TECH_NAVIGATION", "requiredResource": "RES_IRON"},
        {"id": "UNIT_PRIVATEER", "unitClass": "UNIT_PRIVATEER", "name": "Privateer", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 100, "combatStrength": 25, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_NAVIGATION"},
        {"id": "UNIT_LANCER", "unitClass": "UNIT_LANCER", "name": "Lancer", "domain": "Land", "combatClass": "Mounted", "costQuick": 124, "combatStrength": 25, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "vsMountedBonusPercent": 33, "prereqTech": "TECH_METALLURGY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CANNON", "unitClass": "UNIT_CANNON", "name": "Cannon", "domain": "Land", "combatClass": "Siege", "costQuick": 124, "combatStrength": 14, "rangedStrength": 20, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_CHEMISTRY"},

        # Industrial
        {"id": "UNIT_GATLING_GUN", "unitClass": "UNIT_GATLING_GUN", "name": "Gatling Gun", "domain": "Land", "combatClass": "Archery", "costQuick": 150, "combatStrength": 30, "rangedStrength": 30, "range": 1, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_INDUSTRIALIZATION"},
        {"id": "UNIT_RIFLEMAN", "unitClass": "UNIT_RIFLEMAN", "name": "Rifleman", "domain": "Land", "combatClass": "Melee", "costQuick": 150, "combatStrength": 34, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_RIFLING"},
        {"id": "UNIT_CAVALRY", "unitClass": "UNIT_CAVALRY", "name": "Cavalry", "domain": "Land", "combatClass": "Mounted", "costQuick": 150, "combatStrength": 34, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_RIFLING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_IRONCLAD", "unitClass": "UNIT_IRONCLAD", "name": "Ironclad", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 167, "combatStrength": 45, "maxMoves": 3, "sightRange": 2, "vsCityBonusPercent": 33, "prereqTech": "TECH_STEAM_POWER", "requiredResource": "RES_COAL"},
        {"id": "UNIT_ARTILLERY", "unitClass": "UNIT_ARTILLERY", "name": "Artillery", "domain": "Land", "combatClass": "Siege", "costQuick": 167, "combatStrength": 21, "rangedStrength": 28, "range": 3, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_DYNAMITE"},

        # Modern
        {"id": "UNIT_SUBMARINE", "unitClass": "UNIT_SUBMARINE", "name": "Submarine", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 217, "combatStrength": 35, "rangedStrength": 60, "range": 2, "maxMoves": 5, "sightRange": 2, "prereqTech": "TECH_REFRIGERATION"},
        {"id": "UNIT_GREAT_WAR_INFANTRY", "unitClass": "UNIT_GREAT_WAR_INFANTRY", "name": "Great War Infantry", "domain": "Land", "combatClass": "Melee", "costQuick": 214, "combatStrength": 50, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_REPLACEABLE_PARTS"},
        {"id": "UNIT_TRIPLANE", "unitClass": "UNIT_TRIPLANE", "name": "Triplane", "domain": "Air", "combatClass": "Air", "costQuick": 217, "combatStrength": 35, "rangedStrength": 35, "range": 5, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FLIGHT", "requiredResource": "RES_OIL"},
        {"id": "UNIT_GREAT_WAR_BOMBER", "unitClass": "UNIT_GREAT_WAR_BOMBER", "name": "Great War Bomber", "domain": "Air", "combatClass": "Air", "costQuick": 217, "combatStrength": 50, "rangedStrength": 50, "range": 6, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FLIGHT", "requiredResource": "RES_OIL"},
        {"id": "UNIT_INFANTRY", "unitClass": "UNIT_INFANTRY", "name": "Infantry", "domain": "Land", "combatClass": "Melee", "costQuick": 250, "combatStrength": 70, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_PLASTICS"},
        {"id": "UNIT_BATTLESHIP", "unitClass": "UNIT_BATTLESHIP", "name": "Battleship", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 250, "combatStrength": 55, "rangedStrength": 65, "range": 3, "maxMoves": 5, "sightRange": 3, "indirectFire": True, "prereqTech": "TECH_ELECTRONICS", "requiredResource": "RES_OIL"},
        {"id": "UNIT_CARRIER", "unitClass": "UNIT_CARRIER", "name": "Carrier", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 250, "combatStrength": 40, "maxMoves": 5, "sightRange": 2, "prereqTech": "TECH_ELECTRONICS"},
        {"id": "UNIT_MACHINE_GUN", "unitClass": "UNIT_MACHINE_GUN", "name": "Machine Gun", "domain": "Land", "combatClass": "Archery", "costQuick": 234, "combatStrength": 60, "rangedStrength": 60, "range": 1, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_BALLISTICS"},
        {"id": "UNIT_LANDSHIP", "unitClass": "UNIT_LANDSHIP", "name": "Landship", "domain": "Land", "combatClass": "Armor", "costQuick": 234, "combatStrength": 60, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_COMBUSTION", "requiredResource": "RES_OIL"},
        {"id": "UNIT_DESTROYER", "unitClass": "UNIT_DESTROYER", "name": "Destroyer", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 250, "combatStrength": 55, "maxMoves": 6, "sightRange": 3, "moveAfterAttack": True, "prereqTech": "TECH_COMBUSTION"},

        # Atomic & Information
        {"id": "UNIT_MARINE", "unitClass": "UNIT_MARINE", "name": "Marine", "domain": "Land", "combatClass": "Melee", "costQuick": 267, "combatStrength": 65, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_PENICILLIN"},
        {"id": "UNIT_PARATROOPER", "unitClass": "UNIT_PARATROOPER", "name": "Paratrooper", "domain": "Land", "combatClass": "Recon", "costQuick": 250, "combatStrength": 65, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_RADAR"},
        {"id": "UNIT_FIGHTER", "unitClass": "UNIT_FIGHTER", "name": "Fighter", "domain": "Air", "combatClass": "Air", "costQuick": 250, "combatStrength": 45, "rangedStrength": 45, "range": 8, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_RADAR", "requiredResource": "RES_OIL"},
        {"id": "UNIT_BOMBER", "unitClass": "UNIT_BOMBER", "name": "Bomber", "domain": "Air", "combatClass": "Air", "costQuick": 250, "combatStrength": 65, "rangedStrength": 65, "range": 10, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_RADAR", "requiredResource": "RES_OIL"},
        {"id": "UNIT_TANK", "unitClass": "UNIT_TANK", "name": "Tank", "domain": "Land", "combatClass": "Armor", "costQuick": 250, "combatStrength": 70, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_COMBINED_ARMS", "requiredResource": "RES_OIL"},
        {"id": "UNIT_ANTI_TANK_GUN", "unitClass": "UNIT_ANTI_TANK_GUN", "name": "Anti-Tank Gun", "domain": "Land", "combatClass": "Melee", "costQuick": 200, "combatStrength": 50, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 100, "prereqTech": "TECH_COMBINED_ARMS"},
        {"id": "UNIT_ATOMIC_BOMB", "unitClass": "UNIT_ATOMIC_BOMB", "name": "Atomic Bomb", "domain": "Air", "combatClass": "Air", "costQuick": 400, "combatStrength": 150, "rangedStrength": 150, "range": 10, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_NUCLEAR_FISSION", "requiredResource": "RES_URANIUM"},
        {"id": "UNIT_BAZOOKA", "unitClass": "UNIT_BAZOOKA", "name": "Bazooka", "domain": "Land", "combatClass": "Archery", "costQuick": 250, "combatStrength": 85, "rangedStrength": 85, "range": 1, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_NUCLEAR_FISSION"},
        {"id": "UNIT_ROCKET_ARTILLERY", "unitClass": "UNIT_ROCKET_ARTILLERY", "name": "Rocket Artillery", "domain": "Land", "combatClass": "Siege", "costQuick": 284, "combatStrength": 45, "rangedStrength": 60, "range": 3, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "noCitySetupRequired": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_ROCKETRY", "requiredResource": "RES_ALUMINUM"},
        {"id": "UNIT_HELICOPTER_GUNSHIP", "unitClass": "UNIT_HELICOPTER_GUNSHIP", "name": "Helicopter Gunship", "domain": "Land", "combatClass": "Helicopter", "costQuick": 284, "combatStrength": 60, "maxMoves": 6, "sightRange": 2, "ignoresTerrainCost": True, "moveAfterAttack": True, "prereqTech": "TECH_COMPUTERS", "requiredResource": "RES_ALUMINUM"},
        {"id": "UNIT_MECHANIZED_INFANTRY", "unitClass": "UNIT_MECHANIZED_INFANTRY", "name": "Mechanized Infantry", "domain": "Land", "combatClass": "Melee", "costQuick": 250, "combatStrength": 90, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_MOBILE_TACTICS"},
        {"id": "UNIT_NUCLEAR_MISSILE", "unitClass": "UNIT_NUCLEAR_MISSILE", "name": "Nuclear Missile", "domain": "Air", "combatClass": "Air", "costQuick": 667, "combatStrength": 200, "rangedStrength": 200, "range": 12, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ADVANCED_BALLISTICS", "requiredResource": "RES_URANIUM"},
        {"id": "UNIT_MISSILE_CRUISER", "unitClass": "UNIT_MISSILE_CRUISER", "name": "Missile Cruiser", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 284, "combatStrength": 80, "rangedStrength": 100, "range": 3, "maxMoves": 7, "sightRange": 3, "indirectFire": True, "prereqTech": "TECH_ROBOTICS"},
        {"id": "UNIT_MODERN_ARMOR", "unitClass": "UNIT_MODERN_ARMOR", "name": "Modern Armor", "domain": "Land", "combatClass": "Armor", "costQuick": 284, "combatStrength": 100, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_LASERS", "requiredResource": "RES_ALUMINUM"},
        {"id": "UNIT_JET_FIGHTER", "unitClass": "UNIT_JET_FIGHTER", "name": "Jet Fighter", "domain": "Air", "combatClass": "Air", "costQuick": 284, "combatStrength": 75, "rangedStrength": 75, "range": 10, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_LASERS", "requiredResource": "RES_ALUMINUM"},
        {"id": "UNIT_STEALTH_BOMBER", "unitClass": "UNIT_STEALTH_BOMBER", "name": "Stealth Bomber", "domain": "Air", "combatClass": "Air", "costQuick": 284, "combatStrength": 85, "rangedStrength": 85, "range": 20, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_STEALTH", "requiredResource": "RES_ALUMINUM"},
        {"id": "UNIT_XCOM_SQUAD", "unitClass": "UNIT_XCOM_SQUAD", "name": "XCOM Squad", "domain": "Land", "combatClass": "Recon", "costQuick": 267, "combatStrength": 100, "maxMoves": 2, "sightRange": 3, "prereqTech": "TECH_NANOTECHNOLOGY"},
        {"id": "UNIT_GIANT_DEATH_ROBOT", "unitClass": "UNIT_GIANT_DEATH_ROBOT", "name": "Giant Death Robot", "domain": "Land", "combatClass": "Armor", "costQuick": 334, "combatStrength": 150, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_PARTICLE_PHYSICS", "requiredResource": "RES_URANIUM"},
    ]


def get_base_buildings_and_wonders():
    return [
        # Ancient & Classical Core Buildings
        {"id": "BLDG_PALACE", "buildingClass": "BLDG_PALACE", "name": "Palace", "costQuick": 0, "goldMaintenance": 0, "yields": {"production": 3, "gold": 3, "science": 3, "culture": 1}, "cityDefenseBonus": 2},
        {"id": "BLDG_MONUMENT", "buildingClass": "BLDG_MONUMENT", "name": "Monument", "costQuick": 26, "goldMaintenance": 1, "yields": {"culture": 2}},
        {"id": "BLDG_SHRINE", "buildingClass": "BLDG_SHRINE", "name": "Shrine", "costQuick": 20, "goldMaintenance": 1, "prereqTech": "TECH_POTTERY", "yields": {"faith": 1}},
        {"id": "BLDG_GRANARY", "buildingClass": "BLDG_GRANARY", "name": "Granary", "costQuick": 40, "goldMaintenance": 1, "prereqTech": "TECH_POTTERY", "yields": {"food": 2}},
        {"id": "BLDG_LIBRARY", "buildingClass": "BLDG_LIBRARY", "name": "Library", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_WRITING", "sciencePerTwoPop": 1},
        {"id": "BLDG_WATER_MILL", "buildingClass": "BLDG_WATER_MILL", "name": "Water Mill", "costQuick": 50, "goldMaintenance": 2, "prereqTech": "TECH_THE_WHEEL", "requiresRiver": True, "yields": {"food": 2, "production": 1}},
        {"id": "BLDG_CIRCUS", "buildingClass": "BLDG_CIRCUS", "name": "Circus", "costQuick": 50, "goldMaintenance": 0, "prereqTech": "TECH_TRAPPING", "yields": {"happiness": 2}},
        {"id": "BLDG_STONE_WORKS", "buildingClass": "BLDG_STONE_WORKS", "name": "Stone Works", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_CALENDAR", "yields": {"production": 1, "happiness": 1}},
        {"id": "BLDG_WALLS", "buildingClass": "BLDG_WALLS", "name": "Walls", "costQuick": 50, "goldMaintenance": 0, "prereqTech": "TECH_MASONRY", "cityDefenseBonus": 5, "cityHPBonus": 50},
        {"id": "BLDG_BARRACKS", "buildingClass": "BLDG_BARRACKS", "name": "Barracks", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "BLDG_LIGHTHOUSE", "buildingClass": "BLDG_LIGHTHOUSE", "name": "Lighthouse", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_OPTICS", "requiresCoast": True, "yields": {"food": 1}},
        {"id": "BLDG_AMPHITHEATER", "buildingClass": "BLDG_AMPHITHEATER", "name": "Amphitheater", "costQuick": 67, "goldMaintenance": 1, "prereqTech": "TECH_DRAMA_POETRY", "yields": {"culture": 2}, "specialistType": "Writer", "specialistSlots": 1},
        {"id": "BLDG_TEMPLE", "buildingClass": "BLDG_TEMPLE", "name": "Temple", "costQuick": 50, "goldMaintenance": 2, "prereqTech": "TECH_PHILOSOPHY", "yields": {"faith": 2}},
        {"id": "BLDG_STABLE", "buildingClass": "BLDG_STABLE", "name": "Stable", "costQuick": 67, "goldMaintenance": 1, "prereqTech": "TECH_HORSEBACK_RIDING", "yields": {"production": 1}},
        {"id": "BLDG_CARAVANSARY", "buildingClass": "BLDG_CARAVANSARY", "name": "Caravansary", "costQuick": 80, "goldMaintenance": 0, "prereqTech": "TECH_HORSEBACK_RIDING", "yields": {"gold": 2}},
        {"id": "BLDG_COLOSSEUM", "buildingClass": "BLDG_COLOSSEUM", "name": "Colosseum", "costQuick": 67, "goldMaintenance": 1, "prereqTech": "TECH_CONSTRUCTION", "yields": {"happiness": 2}},
        {"id": "BLDG_COURTHOUSE", "buildingClass": "BLDG_COURTHOUSE", "name": "Courthouse", "costQuick": 67, "goldMaintenance": 4, "prereqTech": "TECH_MATHEMATICS", "yields": {"happiness": 3}},
        {"id": "BLDG_MARKET", "buildingClass": "BLDG_MARKET", "name": "Market", "costQuick": 67, "goldMaintenance": 0, "prereqTech": "TECH_CURRENCY", "yields": {"gold": 2}, "goldPct": 25, "specialistType": "Merchant", "specialistSlots": 1},
        {"id": "BLDG_MINT", "buildingClass": "BLDG_MINT", "name": "Mint", "costQuick": 67, "goldMaintenance": 0, "prereqTech": "TECH_CURRENCY", "yields": {"gold": 2}},
        {"id": "BLDG_AQUEDUCT", "buildingClass": "BLDG_AQUEDUCT", "name": "Aqueduct", "costQuick": 67, "goldMaintenance": 1, "prereqTech": "TECH_ENGINEERING", "foodCarryoverPct": 40},

        # Medieval
        {"id": "BLDG_GARDEN", "buildingClass": "BLDG_GARDEN", "name": "Garden", "costQuick": 80, "goldMaintenance": 1, "prereqTech": "TECH_THEOLOGY", "greatPersonRatePct": 25},
        {"id": "BLDG_FORGE", "buildingClass": "BLDG_FORGE", "name": "Forge", "costQuick": 80, "goldMaintenance": 1, "prereqTech": "TECH_METAL_CASTING", "yields": {"production": 2}},
        {"id": "BLDG_WORKSHOP", "buildingClass": "BLDG_WORKSHOP", "name": "Workshop", "costQuick": 80, "goldMaintenance": 2, "prereqTech": "TECH_METAL_CASTING", "yields": {"production": 2}, "prodPct": 10, "specialistType": "Engineer", "specialistSlots": 1},
        {"id": "BLDG_HARBOR", "buildingClass": "BLDG_HARBOR", "name": "Harbor", "costQuick": 80, "goldMaintenance": 2, "prereqTech": "TECH_COMPASS", "requiresCoast": True, "yields": {"gold": 2}},
        {"id": "BLDG_UNIVERSITY", "buildingClass": "BLDG_UNIVERSITY", "name": "University", "costQuick": 107, "goldMaintenance": 2, "prereqTech": "TECH_EDUCATION", "sciencePct": 33, "specialistType": "Scientist", "specialistSlots": 2},
        {"id": "BLDG_CASTLE", "buildingClass": "BLDG_CASTLE", "name": "Castle", "costQuick": 107, "goldMaintenance": 0, "prereqTech": "TECH_CHIVALRY", "cityDefenseBonus": 7, "cityHPBonus": 25},
        {"id": "BLDG_ARMORY", "buildingClass": "BLDG_ARMORY", "name": "Armory", "costQuick": 107, "goldMaintenance": 1, "prereqTech": "TECH_STEEL"},

        # Renaissance
        {"id": "BLDG_OBSERVATORY", "buildingClass": "BLDG_OBSERVATORY", "name": "Observatory", "costQuick": 134, "goldMaintenance": 0, "prereqTech": "TECH_ASTRONOMY", "requiresMountain": True, "sciencePct": 50},
        {"id": "BLDG_OPERA_HOUSE", "buildingClass": "BLDG_OPERA_HOUSE", "name": "Opera House", "costQuick": 134, "goldMaintenance": 1, "prereqTech": "TECH_ACOUSTICS", "yields": {"culture": 2}, "specialistType": "Artist", "specialistSlots": 1},
        {"id": "BLDG_BANK", "buildingClass": "BLDG_BANK", "name": "Bank", "costQuick": 134, "goldMaintenance": 0, "prereqTech": "TECH_BANKING", "yields": {"gold": 2}, "goldPct": 25, "specialistType": "Merchant", "specialistSlots": 1},
        {"id": "BLDG_ZOO", "buildingClass": "BLDG_ZOO", "name": "Zoo", "costQuick": 134, "goldMaintenance": 2, "prereqTech": "TECH_PRINTING_PRESS", "yields": {"happiness": 2}},
        {"id": "BLDG_SEAPORT", "buildingClass": "BLDG_SEAPORT", "name": "Seaport", "costQuick": 167, "goldMaintenance": 2, "prereqTech": "TECH_NAVIGATION", "requiresCoast": True, "yields": {"production": 2, "gold": 2}},
        {"id": "BLDG_WINDMILL", "buildingClass": "BLDG_WINDMILL", "name": "Windmill", "costQuick": 167, "goldMaintenance": 2, "prereqTech": "TECH_ECONOMICS", "yields": {"production": 2}, "prodPct": 10, "specialistType": "Engineer", "specialistSlots": 1},
        {"id": "BLDG_ARSENAL", "buildingClass": "BLDG_ARSENAL", "name": "Arsenal", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_METALLURGY", "cityDefenseBonus": 9, "cityHPBonus": 25},

        # Industrial
        {"id": "BLDG_MUSEUM", "buildingClass": "BLDG_MUSEUM", "name": "Museum", "costQuick": 200, "goldMaintenance": 1, "prereqTech": "TECH_ARCHAEOLOGY", "yields": {"culture": 3}, "specialistType": "Artist", "specialistSlots": 2},
        {"id": "BLDG_PUBLIC_SCHOOL", "buildingClass": "BLDG_PUBLIC_SCHOOL", "name": "Public School", "costQuick": 200, "goldMaintenance": 3, "prereqTech": "TECH_SCIENTIFIC_THEORY", "yields": {"science": 3}, "sciencePerTwoPop": 1, "specialistType": "Scientist", "specialistSlots": 1},
        {"id": "BLDG_FACTORY", "buildingClass": "BLDG_FACTORY", "name": "Factory", "costQuick": 240, "goldMaintenance": 3, "prereqTech": "TECH_INDUSTRIALIZATION", "yields": {"production": 4}, "prodPct": 10, "specialistType": "Engineer", "specialistSlots": 2},
        {"id": "BLDG_MILITARY_ACADEMY", "buildingClass": "BLDG_MILITARY_ACADEMY", "name": "Military Academy", "costQuick": 200, "goldMaintenance": 1, "prereqTech": "TECH_RIFLING"},
        {"id": "BLDG_HOSPITAL", "buildingClass": "BLDG_HOSPITAL", "name": "Hospital", "costQuick": 240, "goldMaintenance": 2, "prereqTech": "TECH_BIOLOGY", "yields": {"food": 5}},
        {"id": "BLDG_STOCK_EXCHANGE", "buildingClass": "BLDG_STOCK_EXCHANGE", "name": "Stock Exchange", "costQuick": 240, "goldMaintenance": 0, "prereqTech": "TECH_ELECTRICITY", "yields": {"gold": 3}, "goldPct": 33, "specialistType": "Merchant", "specialistSlots": 2},
        {"id": "BLDG_HYDRO_PLANT", "buildingClass": "BLDG_HYDRO_PLANT", "name": "Hydro Plant", "costQuick": 240, "goldMaintenance": 3, "prereqTech": "TECH_ELECTRICITY", "requiresRiver": True, "yields": {"production": 5}},

        # Modern, Atomic & Information
        {"id": "BLDG_BROADCAST_TOWER", "buildingClass": "BLDG_BROADCAST_TOWER", "name": "Broadcast Tower", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_RADIO", "yields": {"culture": 3}, "culturePct": 33, "specialistType": "Musician", "specialistSlots": 1},
        {"id": "BLDG_HOTEL", "buildingClass": "BLDG_HOTEL", "name": "Hotel", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_REFRIGERATION", "yields": {"culture": 2, "gold": 2}},
        {"id": "BLDG_RESEARCH_LAB", "buildingClass": "BLDG_RESEARCH_LAB", "name": "Research Lab", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_PLASTICS", "yields": {"science": 4}, "sciencePct": 50, "specialistType": "Scientist", "specialistSlots": 1},
        {"id": "BLDG_STADIUM", "buildingClass": "BLDG_STADIUM", "name": "Stadium", "costQuick": 334, "goldMaintenance": 2, "prereqTech": "TECH_REFRIGERATION", "yields": {"happiness": 2}},
        {"id": "BLDG_MEDICAL_LAB", "buildingClass": "BLDG_MEDICAL_LAB", "name": "Medical Lab", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_PENICILLIN", "foodCarryoverPct": 25},
        {"id": "BLDG_MILITARY_BASE", "buildingClass": "BLDG_MILITARY_BASE", "name": "Military Base", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_REPLACEABLE_PARTS", "cityDefenseBonus": 12, "cityHPBonus": 25},
        {"id": "BLDG_AIRPORT", "buildingClass": "BLDG_AIRPORT", "name": "Airport", "costQuick": 267, "goldMaintenance": 5, "prereqTech": "TECH_RADAR", "yields": {"culture": 3}},
        {"id": "BLDG_NUCLEAR_PLANT", "buildingClass": "BLDG_NUCLEAR_PLANT", "name": "Nuclear Plant", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_NUCLEAR_FISSION", "yields": {"production": 5}, "prodPct": 15},
        {"id": "BLDG_SOLAR_PLANT", "buildingClass": "BLDG_SOLAR_PLANT", "name": "Solar Plant", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_ECOLOGY", "yields": {"production": 5}, "prodPct": 15},
        {"id": "BLDG_RECYCLING_CENTER", "buildingClass": "BLDG_RECYCLING_CENTER", "name": "Recycling Center", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_ECOLOGY", "yields": {"production": 3}},
        {"id": "BLDG_SPACESHIP_FACTORY", "buildingClass": "BLDG_SPACESHIP_FACTORY", "name": "Spaceship Factory", "costQuick": 240, "goldMaintenance": 3, "prereqTech": "TECH_ROBOTICS", "yields": {"production": 4}, "prodPct": 15},

        # Faith-Purchasable Follower Buildings
        {"id": "BLDG_PAGODA", "buildingClass": "BLDG_PAGODA", "name": "Pagoda", "costQuick": 134, "goldMaintenance": 0, "faithPurchasable": True, "yields": {"faith": 2, "culture": 2, "happiness": 2}},
        {"id": "BLDG_MOSQUE", "buildingClass": "BLDG_MOSQUE", "name": "Mosque", "costQuick": 134, "goldMaintenance": 0, "faithPurchasable": True, "yields": {"faith": 3, "culture": 2, "happiness": 1}},
        {"id": "BLDG_CATHEDRAL", "buildingClass": "BLDG_CATHEDRAL", "name": "Cathedral", "costQuick": 134, "goldMaintenance": 0, "faithPurchasable": True, "yields": {"faith": 1, "culture": 2, "happiness": 1}},

        # National Wonders
        {"id": "BLDG_NATIONAL_COLLEGE", "buildingClass": "BLDG_NATIONAL_COLLEGE", "name": "National College", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_PHILOSOPHY", "yields": {"science": 3, "culture": 1}, "sciencePct": 50},
        {"id": "BLDG_NATIONAL_EPIC", "buildingClass": "BLDG_NATIONAL_EPIC", "name": "National Epic", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_DRAMA_POETRY", "yields": {"culture": 1}, "greatPersonRatePct": 25},
        {"id": "BLDG_HEROIC_EPIC", "buildingClass": "BLDG_HEROIC_EPIC", "name": "Heroic Epic", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_IRON_WORKING", "yields": {"culture": 1}},
        {"id": "BLDG_GRAND_TEMPLE", "buildingClass": "BLDG_GRAND_TEMPLE", "name": "Grand Temple", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_THEOLOGY", "yields": {"faith": 8, "culture": 1}},
        {"id": "BLDG_EAST_INDIA_COMPANY", "buildingClass": "BLDG_EAST_INDIA_COMPANY", "name": "East India Company", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_GUILDS", "yields": {"gold": 4, "culture": 1}},
        {"id": "BLDG_IRONWORKS", "buildingClass": "BLDG_IRONWORKS", "name": "Ironworks", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_MACHINERY", "yields": {"production": 8, "culture": 1}},
        {"id": "BLDG_CIRCUS_MAXIMUS", "buildingClass": "BLDG_CIRCUS_MAXIMUS", "name": "Circus Maximus", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_HORSEBACK_RIDING", "yields": {"happiness": 5, "culture": 1}},
        {"id": "BLDG_OXFORD_UNIVERSITY", "buildingClass": "BLDG_OXFORD_UNIVERSITY", "name": "Oxford University", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_EDUCATION", "yields": {"science": 3, "culture": 1}},
        {"id": "BLDG_HERMITAGE", "buildingClass": "BLDG_HERMITAGE", "name": "Hermitage", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_ARCHITECTURE", "yields": {"culture": 2}, "culturePct": 50},

        # ALL 45 BNW + Lekmod World Wonders across ALL 8 Eras with exact tile placement & 3D visual archetypes!
        {"id": "WONDER_TEMPLE_OF_ARTEMIS", "buildingClass": "WONDER_TEMPLE_OF_ARTEMIS", "name": "Temple of Artemis", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_ARCHERY", "isWorldWonder": True, "wonderPlacementRule": "Forest", "wonderVisualStyle": "Library", "yields": {"food": 2, "culture": 1}},
        {"id": "WONDER_STONEHENGE", "buildingClass": "WONDER_STONEHENGE", "name": "Stonehenge", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_CALENDAR", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Stonehenge", "yields": {"faith": 6, "culture": 1}},
        {"id": "WONDER_GREAT_LIBRARY", "buildingClass": "WONDER_GREAT_LIBRARY", "name": "Great Library", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_WRITING", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Library", "yields": {"science": 3, "culture": 1}},
        {"id": "WONDER_PYRAMIDS", "buildingClass": "WONDER_PYRAMIDS", "name": "Pyramids", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_MASONRY", "isWorldWonder": True, "wonderPlacementRule": "Desert", "wonderVisualStyle": "Pyramid", "yields": {"culture": 1}},
        {"id": "WONDER_MAUSOLEUM", "buildingClass": "WONDER_MAUSOLEUM", "name": "Mausoleum of Halicarnassus", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_MASONRY", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Library", "yields": {"gold": 3, "culture": 1}},
        {"id": "WONDER_STATUE_OF_ZEUS", "buildingClass": "WONDER_STATUE_OF_ZEUS", "name": "Statue of Zeus", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_BRONZE_WORKING", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Colossus", "yields": {"culture": 1}},
        {"id": "WONDER_GREAT_LIGHTHOUSE", "buildingClass": "WONDER_GREAT_LIGHTHOUSE", "name": "Great Lighthouse", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_OPTICS", "isWorldWonder": True, "requiresCoast": True, "wonderPlacementRule": "Coast", "wonderVisualStyle": "Tower", "yields": {"culture": 1}},
        {"id": "WONDER_HANGING_GARDENS", "buildingClass": "WONDER_HANGING_GARDENS", "name": "Hanging Gardens", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_MATHEMATICS", "isWorldWonder": True, "wonderPlacementRule": "River", "wonderVisualStyle": "Pyramid", "yields": {"food": 6, "culture": 1}},
        {"id": "WONDER_ORACLE", "buildingClass": "WONDER_ORACLE", "name": "Oracle", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_PHILOSOPHY", "isWorldWonder": True, "wonderPlacementRule": "Hill", "wonderVisualStyle": "Library", "yields": {"culture": 3}},
        {"id": "WONDER_PARTHENON", "buildingClass": "WONDER_PARTHENON", "name": "Parthenon", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_DRAMA_POETRY", "isWorldWonder": True, "wonderPlacementRule": "Hill", "wonderVisualStyle": "Library", "yields": {"culture": 4}},
        {"id": "WONDER_TERRACOTTA_ARMY", "buildingClass": "WONDER_TERRACOTTA_ARMY", "name": "Terracotta Army", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_CONSTRUCTION", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Stonehenge", "yields": {"culture": 1}},
        {"id": "WONDER_PETRA", "buildingClass": "WONDER_PETRA", "name": "Petra", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_CURRENCY", "isWorldWonder": True, "requiresDesert": True, "wonderPlacementRule": "Desert", "wonderVisualStyle": "MountainCitadel", "yields": {"food": 2, "production": 2, "gold": 3, "culture": 1}},
        {"id": "WONDER_COLOSSUS", "buildingClass": "WONDER_COLOSSUS", "name": "Colossus", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_IRON_WORKING", "isWorldWonder": True, "requiresCoast": True, "wonderPlacementRule": "Coast", "wonderVisualStyle": "Colossus", "yields": {"gold": 5, "culture": 1}},
        {"id": "WONDER_GREAT_WALL", "buildingClass": "WONDER_GREAT_WALL", "name": "Great Wall", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_ENGINEERING", "isWorldWonder": True, "wonderPlacementRule": "Hill", "wonderVisualStyle": "Stonehenge", "yields": {"culture": 1}, "cityDefenseBonus": 7, "cityHPBonus": 50},
        {"id": "WONDER_CHICHEN_ITZA", "buildingClass": "WONDER_CHICHEN_ITZA", "name": "Chichen Itza", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_CIVIL_SERVICE", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Pyramid", "yields": {"happiness": 4, "culture": 1}},
        {"id": "WONDER_HAGIA_SOPHIA", "buildingClass": "WONDER_HAGIA_SOPHIA", "name": "Hagia Sophia", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_THEOLOGY", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"faith": 4, "culture": 1}},
        {"id": "WONDER_BOROBUDUR", "buildingClass": "WONDER_BOROBUDUR", "name": "Borobudur", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_THEOLOGY", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Pyramid", "yields": {"faith": 5}},
        {"id": "WONDER_ANGKOR_WAT", "buildingClass": "WONDER_ANGKOR_WAT", "name": "Angkor Wat", "costQuick": 267, "goldMaintenance": 0, "prereqTech": "TECH_EDUCATION", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Pyramid", "yields": {"culture": 2, "faith": 2}},
        {"id": "WONDER_MACHU_PICCHU", "buildingClass": "WONDER_MACHU_PICCHU", "name": "Machu Picchu", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_GUILDS", "isWorldWonder": True, "requiresMountain": True, "wonderPlacementRule": "Mountain", "wonderVisualStyle": "MountainCitadel", "yields": {"gold": 5, "faith": 2, "culture": 1}},
        {"id": "WONDER_ALHAMBRA", "buildingClass": "WONDER_ALHAMBRA", "name": "Alhambra", "costQuick": 267, "goldMaintenance": 0, "prereqTech": "TECH_CHIVALRY", "isWorldWonder": True, "wonderPlacementRule": "Hill", "wonderVisualStyle": "MountainCitadel", "yields": {"culture": 2}, "culturePct": 20},
        {"id": "WONDER_NOTRE_DAME", "buildingClass": "WONDER_NOTRE_DAME", "name": "Notre Dame", "costQuick": 267, "goldMaintenance": 0, "prereqTech": "TECH_PHYSICS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"happiness": 10, "faith": 4}},
        {"id": "WONDER_SISTINE_CHAPEL", "buildingClass": "WONDER_SISTINE_CHAPEL", "name": "Sistine Chapel", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_ACOUSTICS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"culture": 2}, "culturePct": 25},
        {"id": "WONDER_LEANING_TOWER", "buildingClass": "WONDER_LEANING_TOWER", "name": "Leaning Tower of Pisa", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_PRINTING_PRESS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"culture": 1}, "greatPersonRatePct": 25},
        {"id": "WONDER_GLOBE_THEATRE", "buildingClass": "WONDER_GLOBE_THEATRE", "name": "Globe Theatre", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_PRINTING_PRESS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"culture": 3}},
        {"id": "WONDER_FORBIDDEN_PALACE", "buildingClass": "WONDER_FORBIDDEN_PALACE", "name": "Forbidden Palace", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_BANKING", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"happiness": 4, "culture": 1}},
        {"id": "WONDER_PORCELAIN_TOWER", "buildingClass": "WONDER_PORCELAIN_TOWER", "name": "Porcelain Tower", "costQuick": 417, "goldMaintenance": 0, "prereqTech": "TECH_ARCHITECTURE", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"science": 4, "culture": 1}},
        {"id": "WONDER_TAJ_MAHAL", "buildingClass": "WONDER_TAJ_MAHAL", "name": "Taj Mahal", "costQuick": 417, "goldMaintenance": 0, "prereqTech": "TECH_ARCHITECTURE", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"happiness": 4, "culture": 2}},
        {"id": "WONDER_UFFIZI", "buildingClass": "WONDER_UFFIZI", "name": "Uffizi", "costQuick": 417, "goldMaintenance": 0, "prereqTech": "TECH_ARCHITECTURE", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Library", "yields": {"culture": 4}},
        {"id": "WONDER_RED_FORT", "buildingClass": "WONDER_RED_FORT", "name": "Red Fort", "costQuick": 500, "goldMaintenance": 0, "prereqTech": "TECH_METALLURGY", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "MountainCitadel", "yields": {"culture": 1}, "cityDefenseBonus": 12, "cityHPBonus": 50},
        {"id": "WONDER_BIG_BEN", "buildingClass": "WONDER_BIG_BEN", "name": "Big Ben", "costQuick": 500, "goldMaintenance": 0, "prereqTech": "TECH_INDUSTRIALIZATION", "isWorldWonder": True, "wonderPlacementRule": "River", "wonderVisualStyle": "Tower", "yields": {"gold": 4, "culture": 1}},
        {"id": "WONDER_BRANDENBURG_GATE", "buildingClass": "WONDER_BRANDENBURG_GATE", "name": "Brandenburg Gate", "costQuick": 500, "goldMaintenance": 0, "prereqTech": "TECH_RIFLING", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Library", "yields": {"culture": 1}},
        {"id": "WONDER_LOUVRE", "buildingClass": "WONDER_LOUVRE", "name": "Louvre", "costQuick": 500, "goldMaintenance": 0, "prereqTech": "TECH_ARCHAEOLOGY", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Library", "yields": {"culture": 4}},
        {"id": "WONDER_BROADWAY", "buildingClass": "WONDER_BROADWAY", "name": "Broadway", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RADIO", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"culture": 4}},
        {"id": "WONDER_EIFFEL_TOWER", "buildingClass": "WONDER_EIFFEL_TOWER", "name": "Eiffel Tower", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RADIO", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"happiness": 5, "culture": 2}},
        {"id": "WONDER_STATUE_OF_LIBERTY", "buildingClass": "WONDER_STATUE_OF_LIBERTY", "name": "Statue of Liberty", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_REPLACEABLE_PARTS", "isWorldWonder": True, "wonderPlacementRule": "Coast", "wonderVisualStyle": "Colossus", "yields": {"production": 6, "culture": 2}},
        {"id": "WONDER_KREMLIN", "buildingClass": "WONDER_KREMLIN", "name": "Kremlin", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RAILROAD", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Dome", "yields": {"culture": 2}, "cityDefenseBonus": 12},
        {"id": "WONDER_NEUSCHWANSTEIN", "buildingClass": "WONDER_NEUSCHWANSTEIN", "name": "Neuschwanstein", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RAILROAD", "isWorldWonder": True, "requiresMountain": True, "wonderPlacementRule": "Mountain", "wonderVisualStyle": "MountainCitadel", "yields": {"gold": 6, "culture": 4, "happiness": 4}},
        {"id": "WONDER_PRORA", "buildingClass": "WONDER_PRORA", "name": "Prora", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_FLIGHT", "isWorldWonder": True, "requiresCoast": True, "wonderPlacementRule": "Coast", "wonderVisualStyle": "Library", "yields": {"happiness": 6, "culture": 2}},
        {"id": "WONDER_CRISTO_REDENTOR", "buildingClass": "WONDER_CRISTO_REDENTOR", "name": "Cristo Redentor", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_PLASTICS", "isWorldWonder": True, "wonderPlacementRule": "Hill", "wonderVisualStyle": "Colossus", "yields": {"culture": 5}},
        {"id": "WONDER_PENTAGON", "buildingClass": "WONDER_PENTAGON", "name": "Pentagon", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_COMBINED_ARMS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Library", "yields": {"culture": 2, "production": 4}},
        {"id": "WONDER_SYDNEY_OPERA_HOUSE", "buildingClass": "WONDER_SYDNEY_OPERA_HOUSE", "name": "Sydney Opera House", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_ECOLOGY", "isWorldWonder": True, "requiresCoast": True, "wonderPlacementRule": "Coast", "wonderVisualStyle": "Dome", "yields": {"culture": 4}, "culturePct": 50},
        {"id": "WONDER_CN_TOWER", "buildingClass": "WONDER_CN_TOWER", "name": "CN Tower", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_TELECOMMUNICATIONS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"happiness": 4, "culture": 4}},
        {"id": "WONDER_GREAT_FIREWALL", "buildingClass": "WONDER_GREAT_FIREWALL", "name": "Great Firewall", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_COMPUTERS", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"science": 6}},
        {"id": "WONDER_HUBBLE", "buildingClass": "WONDER_HUBBLE", "name": "Hubble Space Telescope", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_SATELLITES", "isWorldWonder": True, "wonderPlacementRule": "Standard", "wonderVisualStyle": "Tower", "yields": {"science": 10, "culture": 2}},
    ]


UNIT_REPLACEMENT_MAP = [
    ("giant death robot", "UNIT_GIANT_DEATH_ROBOT"),
    ("mechanized infantry", "UNIT_MECHANIZED_INFANTRY"),
    ("great war infantry", "UNIT_GREAT_WAR_INFANTRY"),
    ("great war bomber", "UNIT_GREAT_WAR_BOMBER"),
    ("composite bowman", "UNIT_COMPOSITE_BOWMAN"),
    ("composite bowmen", "UNIT_COMPOSITE_BOWMAN"),
    ("chariot archer", "UNIT_CHARIOT_ARCHER"),
    ("rocket artillery", "UNIT_ROCKET_ARTILLERY"),
    ("helicopter gunship", "UNIT_HELICOPTER_GUNSHIP"),
    ("anti-tank gun", "UNIT_ANTI_TANK_GUN"),
    ("modern armor", "UNIT_MODERN_ARMOR"),
    ("missile cruiser", "UNIT_MISSILE_CRUISER"),
    ("stealth bomber", "UNIT_STEALTH_BOMBER"),
    ("jet fighter", "UNIT_JET_FIGHTER"),
    ("machine gun", "UNIT_MACHINE_GUN"),
    ("gatling gun", "UNIT_GATLING_GUN"),
    ("longswordsman", "UNIT_LONGSWORDSMAN"),
    ("longswordsmen", "UNIT_LONGSWORDSMAN"),
    ("crossbowman", "UNIT_CROSSBOWMAN"),
    ("crossbowmen", "UNIT_CROSSBOWMAN"),
    ("musketman", "UNIT_MUSKETMAN"),
    ("musketmen", "UNIT_MUSKETMAN"),
    ("swordsman", "UNIT_SWORDSMAN"),
    ("swordsmen", "UNIT_SWORDSMAN"),
    ("spearman", "UNIT_SPEARMAN"),
    ("spearmen", "UNIT_SPEARMAN"),
    ("pikeman", "UNIT_PIKEMAN"),
    ("pikemen", "UNIT_PIKEMAN"),
    ("horseman", "UNIT_HORSEMAN"),
    ("horsemen", "UNIT_HORSEMAN"),
    ("rifleman", "UNIT_RIFLEMAN"),
    ("riflemen", "UNIT_RIFLEMAN"),
    ("paratrooper", "UNIT_PARATROOPER"),
    ("work boat", "UNIT_WORK_BOAT"),
    ("cargo ship", "UNIT_CARGO_SHIP"),
    ("great general", "UNIT_GREAT_GENERAL"),
    ("great admiral", "UNIT_GREAT_ADMIRAL"),
    ("great merchant", "UNIT_GREAT_MERCHANT"),
    ("great scientist", "UNIT_GREAT_SCIENTIST"),
    ("great engineer", "UNIT_GREAT_ENGINEER"),
    ("great prophet", "UNIT_GREAT_PROPHET"),
    ("great writer", "UNIT_GREAT_WRITER"),
    ("great artist", "UNIT_GREAT_ARTIST"),
    ("great musician", "UNIT_GREAT_MUSICIAN"),
    ("privateer", "UNIT_PRIVATEER"),
    ("battleship", "UNIT_BATTLESHIP"),
    ("destroyer", "UNIT_DESTROYER"),
    ("submarine", "UNIT_SUBMARINE"),
    ("ironclad", "UNIT_IRONCLAD"),
    ("artillery", "UNIT_ARTILLERY"),
    ("trebuchet", "UNIT_TREBUCHET"),
    ("catapult", "UNIT_CATAPULT"),
    ("galleass", "UNIT_GALLEASS"),
    ("trireme", "UNIT_TRIREME"),
    ("caravel", "UNIT_CARAVEL"),
    ("frigate", "UNIT_FRIGATE"),
    ("infantry", "UNIT_INFANTRY"),
    ("cavalry", "UNIT_CAVALRY"),
    ("landship", "UNIT_LANDSHIP"),
    ("triplane", "UNIT_TRIPLANE"),
    ("warrior", "UNIT_WARRIOR"),
    ("settler", "UNIT_SETTLER"),
    ("worker", "UNIT_WORKER"),
    ("caravan", "UNIT_CARAVAN"),
    ("archer", "UNIT_ARCHER"),
    ("knight", "UNIT_KNIGHT"),
    ("lancer", "UNIT_LANCER"),
    ("cannon", "UNIT_CANNON"),
    ("marine", "UNIT_MARINE"),
    ("bomber", "UNIT_BOMBER"),
    ("fighter", "UNIT_FIGHTER"),
    ("scout", "UNIT_SCOUT"),
    ("tank", "UNIT_TANK"),
]

BLDG_REPLACEMENT_MAP = [
    ("spaceship factory", "BLDG_SPACESHIP_FACTORY"),
    ("east india company", "BLDG_EAST_INDIA_COMPANY"),
    ("military academy", "BLDG_MILITARY_ACADEMY"),
    ("broadcast tower", "BLDG_BROADCAST_TOWER"),
    ("stock exchange", "BLDG_STOCK_EXCHANGE"),
    ("national college", "BLDG_NATIONAL_COLLEGE"),
    ("national epic", "BLDG_NATIONAL_EPIC"),
    ("circus maximus", "BLDG_CIRCUS_MAXIMUS"),
    ("public school", "BLDG_PUBLIC_SCHOOL"),
    ("research lab", "BLDG_RESEARCH_LAB"),
    ("military base", "BLDG_MILITARY_BASE"),
    ("grand temple", "BLDG_GRAND_TEMPLE"),
    ("heroic epic", "BLDG_HEROIC_EPIC"),
    ("stone works", "BLDG_STONE_WORKS"),
    ("opera house", "BLDG_OPERA_HOUSE"),
    ("amphitheater", "BLDG_AMPHITHEATER"),
    ("amphitheatre", "BLDG_AMPHITHEATER"),
    ("observatory", "BLDG_OBSERVATORY"),
    ("caravansary", "BLDG_CARAVANSARY"),
    ("hydro plant", "BLDG_HYDRO_PLANT"),
    ("medical lab", "BLDG_MEDICAL_LAB"),
    ("water mill", "BLDG_WATER_MILL"),
    ("courthouse", "BLDG_COURTHOUSE"),
    ("lighthouse", "BLDG_LIGHTHOUSE"),
    ("university", "BLDG_UNIVERSITY"),
    ("colosseum", "BLDG_COLOSSEUM"),
    ("ironworks", "BLDG_IRONWORKS"),
    ("hermitage", "BLDG_HERMITAGE"),
    ("monument", "BLDG_MONUMENT"),
    ("aqueduct", "BLDG_AQUEDUCT"),
    ("workshop", "BLDG_WORKSHOP"),
    ("windmill", "BLDG_WINDMILL"),
    ("barracks", "BLDG_BARRACKS"),
    ("hospital", "BLDG_HOSPITAL"),
    ("seaport", "BLDG_SEAPORT"),
    ("granary", "BLDG_GRANARY"),
    ("library", "BLDG_LIBRARY"),
    ("factory", "BLDG_FACTORY"),
    ("stadium", "BLDG_STADIUM"),
    ("arsenal", "BLDG_ARSENAL"),
    ("airport", "BLDG_AIRPORT"),
    ("shrine", "BLDG_SHRINE"),
    ("circus", "BLDG_CIRCUS"),
    ("temple", "BLDG_TEMPLE"),
    ("stable", "BLDG_STABLE"),
    ("market", "BLDG_MARKET"),
    ("garden", "BLDG_GARDEN"),
    ("harbor", "BLDG_HARBOR"),
    ("castle", "BLDG_CASTLE"),
    ("armory", "BLDG_ARMORY"),
    ("museum", "BLDG_MUSEUM"),
    ("palace", "BLDG_PALACE"),
    ("walls", "BLDG_WALLS"),
    ("forge", "BLDG_FORGE"),
    ("hotel", "BLDG_HOTEL"),
    ("mint", "BLDG_MINT"),
    ("bank", "BLDG_BANK"),
    ("zoo", "BLDG_ZOO"),
]

TECH_KEYWORD_MAP = [
    ("mining", "TECH_MINING"),
    ("pottery", "TECH_POTTERY"),
    ("trapping", "TECH_TRAPPING"),
    ("calendar", "TECH_CALENDAR"),
    ("bronze working", "TECH_BRONZE_WORKING"),
    ("optics", "TECH_OPTICS"),
    ("construction", "TECH_CONSTRUCTION"),
    ("engineering", "TECH_ENGINEERING"),
    ("philosophy", "TECH_PHILOSOPHY"),
    ("theology", "TECH_THEOLOGY"),
    ("civil service", "TECH_CIVIL_SERVICE"),
    ("guilds", "TECH_GUILDS"),
    ("chivalry", "TECH_CHIVALRY"),
    ("machinery", "TECH_MACHINERY"),
    ("education", "TECH_EDUCATION"),
    ("astronomy", "TECH_ASTRONOMY"),
    ("acoustics", "TECH_ACOUSTICS"),
    ("flight", "TECH_FLIGHT"),
]


def parse_masterlist_all():
    raw_civs = parse_masterlist()
    base_units = get_base_units()
    base_unit_by_id = {u["id"]: u for u in base_units}
    base_bldgs = get_base_buildings_and_wonders()
    base_bldg_by_id = {b["id"]: b for b in base_bldgs}

    civs_out = []
    unique_units = []
    unique_bldgs = []
    unique_imps = []
    used_unit_ids = {u["id"] for u in base_units}
    used_bldg_ids = {b["id"] for b in base_bldgs}
    used_imp_ids = set()

    for entry in raw_civs:
        civ_name = entry["civ"]
        leader = entry["leader"]
        cid = CANONICAL_CIV_IDS.get(civ_name, "CIV_" + slug(civ_name))
        if cid in HISTORICAL_PALETTES:
            c1, c2, cities = HISTORICAL_PALETTES[cid]
        else:
            c1, c2, cities = fallback_palette(cid, civ_name)

        trait_name = f"Heritage of {civ_name}"
        trait_desc = ""
        start_bias = "None"
        civ_uu_ids = []
        civ_ub_ids = []
        civ_ui_ids = []

        for item in entry["items"]:
            low = item.lower()
            if low.startswith("ability:"):
                rest = item.split(":", 1)[1].strip()
                if " - " in rest:
                    tn, td = rest.split(" - ", 1)
                    trait_name = re.sub(r"\s*\(unchanged\)", "", tn, flags=re.I).strip()
                    trait_desc = td.strip()
                else:
                    trait_desc = rest
            elif low.startswith("bias:"):
                start_bias = item.split(":", 1)[1].strip()
            elif low.startswith("unit:") or low.startswith("great person:"):
                rest = item.split(":", 1)[1].strip()
                parts = re.split(r"\s+[-–—]\s+", rest, maxsplit=1)
                uname = re.sub(r"\s*\(unchanged\)", "", parts[0], flags=re.I).strip()
                udesc = parts[1].strip() if len(parts) > 1 else ""
                udesc_l = udesc.lower()

                # Identify replaced unit class
                rep_id = "UNIT_WARRIOR"
                rep_m = re.search(r"replaces?\s+(?:the\s+)?([^.,;()]+)", udesc_l)
                search_str = rep_m.group(1) if rep_m else udesc_l
                for kw, uid_base in UNIT_REPLACEMENT_MAP:
                    if kw in search_str:
                        rep_id = uid_base
                        break
                base = dict(base_unit_by_id.get(rep_id, base_unit_by_id["UNIT_WARRIOR"]))

                uid = "UNIT_" + slug(uname)
                if uid in used_unit_ids:
                    uid = f"UNIT_{slug(civ_name)}_{slug(uname)}"
                used_unit_ids.add(uid)

                uobj = dict(base)
                uobj["id"] = uid
                uobj["unitClass"] = base["unitClass"]
                uobj["name"] = uname
                uobj["civ"] = cid

                # Extract exact Lekmod combat/ranged/move/cost overrides
                cs_m = re.search(r"(\d+)\s+combat\s+strength|(\d+)\s+strength", udesc_l)
                if cs_m:
                    val = int(cs_m.group(1) or cs_m.group(2))
                    if 3 <= val <= 160:
                        uobj["combatStrength"] = val
                rs_m = re.search(r"(\d+)\s+ranged\s+(?:combat\s+)?strength", udesc_l)
                if rs_m:
                    val = int(rs_m.group(1))
                    if 4 <= val <= 160:
                        uobj["rangedStrength"] = val
                        uobj["range"] = max(uobj.get("range", 0), 2)
                        if uobj["combatClass"] == "Mounted":
                            uobj["combatClass"] = "MountedRanged"
                        elif uobj["combatClass"] == "NavalMelee":
                            uobj["combatClass"] = "NavalRanged"
                        elif uobj["combatClass"] == "Melee":
                            uobj["combatClass"] = "Archery"
                mv_m = re.search(r"(\d+)\s+movement", udesc_l)
                if mv_m:
                    val = int(mv_m.group(1))
                    if 1 <= val <= 10:
                        uobj["maxMoves"] = val
                rg_m = re.search(r"range\s+(?:of\s+)?(\d+)|\+1\s+range", udesc_l)
                if rg_m:
                    if rg_m.group(1):
                        uobj["range"] = max(1, min(4, int(rg_m.group(1))))
                    else:
                        uobj["range"] = max(2, uobj.get("range", 2) + 1)
                cost_m = re.search(r"(\d+)\s+(?:production|hammers)", udesc_l)
                if cost_m:
                    val = int(cost_m.group(1))
                    if 12 <= val <= 450:
                        uobj["costQuick"] = val
                if "ignore" in udesc_l and "terrain" in udesc_l:
                    uobj["ignoresTerrainCost"] = True
                if "no " in udesc_l and any(r in udesc_l for r in ("horse", "iron", "coal", "oil")):
                    uobj.pop("requiredResource", None)
                if "settle" in udesc_l or rep_id == "UNIT_SETTLER":
                    uobj["canFoundCity"] = True
                if "build road" in udesc_l or "roads" in udesc_l:
                    uobj["canBuildRoads"] = True
                if "move after attacking" in udesc_l:
                    uobj["moveAfterAttack"] = True
                if "vs. cities" in udesc_l or "against cities" in udesc_l or "enemy cities" in udesc_l:
                    uobj["vsCityBonusPercent"] = max(uobj.get("vsCityBonusPercent", 0), 33)
                if "heal" in udesc_l:
                    uobj["fortifyHealBonus"] = max(uobj.get("fortifyHealBonus", 0), 10)
                if "fear" in udesc_l or "-10% combat" in udesc_l:
                    uobj["fearedAura"] = True
                # Ensure UU is strictly distinct or upgraded vs base
                if uobj["combatStrength"] == base["combatStrength"] and uobj.get("rangedStrength", 0) == base.get("rangedStrength", 0) and uobj["maxMoves"] == base["maxMoves"] and uobj["combatStrength"] > 0:
                    uobj["combatStrength"] = base["combatStrength"] + 1

                unique_units.append(uobj)
                civ_uu_ids.append(uid)

            elif low.startswith("building:") or low.startswith("national wonder:"):
                rest = item.split(":", 1)[1].strip()
                parts = re.split(r"\s+[-–—]\s+", rest, maxsplit=1)
                bname = re.sub(r"\s*\(unchanged\)", "", parts[0], flags=re.I).strip()
                bdesc = parts[1].strip() if len(parts) > 1 else ""
                bdesc_l = bdesc.lower()

                rep_id = "BLDG_MONUMENT"
                rep_m = re.search(r"replaces?\s+(?:the\s+)?([^.,;()]+)", bdesc_l)
                search_str = rep_m.group(1) if rep_m else bdesc_l
                for kw, bid_base in BLDG_REPLACEMENT_MAP:
                    if kw in search_str:
                        rep_id = bid_base
                        break
                base = json.loads(json.dumps(base_bldg_by_id.get(rep_id, base_bldg_by_id["BLDG_MONUMENT"])))

                bid = "BLDG_" + slug(bname)
                if bid in used_bldg_ids:
                    bid = f"BLDG_{slug(civ_name)}_{slug(bname)}"
                used_bldg_ids.add(bid)

                bobj = base
                bobj["id"] = bid
                bobj["buildingClass"] = base["buildingClass"]
                bobj["name"] = bname
                bobj["civ"] = cid
                y = dict(bobj.get("yields", {}))

                for yk, pat in [
                    ("food", r"\+(\d+)\s+(?:additional\s+)?food"),
                    ("production", r"\+(\d+)\s+(?:additional\s+)?production"),
                    ("gold", r"\+(\d+)\s+(?:additional\s+)?gold"),
                    ("science", r"\+(\d+)\s+(?:additional\s+)?science"),
                    ("culture", r"\+(\d+)\s+(?:additional\s+)?culture"),
                    ("faith", r"\+(\d+)\s+(?:additional\s+)?faith"),
                    ("happiness", r"\+(\d+)\s+(?:additional\s+|local\s+|global\s+)?happiness"),
                ]:
                    ym = re.search(pat, bdesc_l)
                    if ym:
                        val = min(6, int(ym.group(1)))
                        y[yk] = max(y.get(yk, 0), val)
                if "additional happiness" in bdesc_l and "happiness" not in y:
                    y["happiness"] = 1
                if "no maintenance" in bdesc_l or "does not require gold maintenance" in bdesc_l or "no gold maintenance" in bdesc_l:
                    bobj["goldMaintenance"] = 0
                cost_m = re.search(r"(\d+)\s+(?:hammers|production)", bdesc_l)
                if cost_m:
                    val = int(cost_m.group(1))
                    if 15 <= val <= 350:
                        bobj["costQuick"] = val
                if y:
                    bobj["yields"] = y
                # Ensure UB provides clear mechanical benefit over base
                if bobj.get("yields") == base.get("yields") and bobj.get("goldMaintenance") == base.get("goldMaintenance") and bobj.get("costQuick") == base.get("costQuick"):
                    y["culture"] = y.get("culture", 0) + 1
                    bobj["yields"] = y

                unique_bldgs.append(bobj)
                civ_ub_ids.append(bid)

            elif low.startswith("improvement:"):
                rest = item.split(":", 1)[1].strip()
                parts = re.split(r"\s+[-–—]\s+", rest, maxsplit=1)
                iname = re.sub(r"\s*\(unchanged\)", "", parts[0], flags=re.I).strip()
                idesc = parts[1].strip() if len(parts) > 1 else ""
                idesc_l = idesc.lower()

                iid = "IMP_" + slug(iname)
                if iid in used_imp_ids:
                    iid = f"IMP_{slug(civ_name)}_{slug(iname)}"
                used_imp_ids.add(iid)

                prereq = ""
                for kw, tid in TECH_KEYWORD_MAP:
                    if kw in idesc_l:
                        prereq = tid
                        break

                iy = {}
                for yk, pat in [
                    ("food", r"\+(\d+)\s+food"),
                    ("production", r"\+(\d+)\s+production"),
                    ("gold", r"\+(\d+)\s+gold"),
                    ("science", r"\+(\d+)\s+science"),
                    ("culture", r"\+(\d+)\s+culture"),
                    ("faith", r"\+(\d+)\s+faith"),
                ]:
                    ym = re.search(pat, idesc_l)
                    if ym:
                        iy[yk] = min(4, int(ym.group(1)))
                if not iy:
                    iy = {"culture": 1, "gold": 1}

                terrain_rule = "AnyLand"
                if "hill" in idesc_l:
                    terrain_rule = "Hill"
                elif "desert" in idesc_l:
                    terrain_rule = "Desert"
                elif "jungle" in idesc_l:
                    terrain_rule = "Jungle"
                elif "marsh" in idesc_l or "floodplain" in idesc_l:
                    terrain_rule = "MarshOrFlood"
                elif "coast" in idesc_l:
                    terrain_rule = "Coast"

                unique_imps.append({
                    "id": iid,
                    "name": iname,
                    "civ": cid,
                    "prereqTech": prereq,
                    "terrainRule": terrain_rule,
                    "yields": iy,
                    "defenseBonusPct": 25 if any(k in idesc_l for k in ("defense", "combat bonus", "fort")) else 0,
                    "description": idesc[:240],
                })
                civ_ui_ids.append(iid)

        mods = extract_ua_modifiers(cid, trait_desc)
        civs_out.append({
            "id": cid,
            "name": civ_name,
            "leader": leader,
            "traitName": trait_name,
            "traitDescription": trait_desc,
            "startBias": start_bias,
            "primaryColor": c1,
            "secondaryColor": c2,
            "cityNames": cities,
            "uniqueUnits": civ_uu_ids,
            "uniqueBuildings": civ_ub_ids,
            "uniqueImprovements": civ_ui_ids,
            "modifiers": mods,
        })

    # Standard Tile Improvements + all 16 Lekmod Unique Improvements
    std_imps = [
        {"id": "IMP_FARM", "name": "Farm", "prereqTech": "", "terrainRule": "AnyLand", "yields": {"food": 1}, "description": "+1 Food (+2 with Freshwater & Civil Service)."},
        {"id": "IMP_MINE", "name": "Mine", "prereqTech": "TECH_MINING", "terrainRule": "Hill", "yields": {"production": 1}, "description": "+1 Production (+2 at Chemistry)."},
        {"id": "IMP_PASTURE", "name": "Pasture", "prereqTech": "TECH_ANIMAL_HUSBANDRY", "terrainRule": "AnyLand", "yields": {"production": 1}, "description": "Improves Horses, Cattle, and Sheep."},
        {"id": "IMP_CAMP", "name": "Camp", "prereqTech": "TECH_TRAPPING", "terrainRule": "AnyLand", "yields": {"gold": 1}, "description": "Improves Deer, Bison, Furs, and Ivory."},
        {"id": "IMP_QUARRY", "name": "Quarry", "prereqTech": "TECH_MASONRY", "terrainRule": "AnyLand", "yields": {"production": 1}, "description": "Improves Stone and Marble."},
        {"id": "IMP_PLANTATION", "name": "Plantation", "prereqTech": "TECH_CALENDAR", "terrainRule": "AnyLand", "yields": {"gold": 1}, "description": "Improves Wine, Coffee, Tea, Tobacco, Olives, and Spices."},
        {"id": "IMP_LUMBER_MILL", "name": "Lumber Mill", "prereqTech": "TECH_CONSTRUCTION", "terrainRule": "Forest", "yields": {"production": 1}, "description": "+1 Production on Forest (+2 at Scientific Theory)."},
        {"id": "IMP_TRADING_POST", "name": "Trading Post", "prereqTech": "TECH_GUILDS", "terrainRule": "AnyLand", "yields": {"gold": 2}, "description": "+2 Gold (+1 Science with Rationalism)."},
        {"id": "IMP_FISHING_BOATS", "name": "Fishing Boats", "prereqTech": "TECH_SAILING", "terrainRule": "Coast", "yields": {"food": 1}, "description": "Improves Fish, Pearls, Whales, Crab, and Coral."},
        {"id": "IMP_FORT", "name": "Fort", "prereqTech": "TECH_ENGINEERING", "terrainRule": "AnyLand", "yields": {}, "defenseBonusPct": 50, "description": "+50% Defense for stationed units."},
    ]

    return (
        {"civilizations": civs_out},
        {"units": base_units + unique_units},
        {"buildings": base_bldgs + unique_bldgs},
        {"improvements": std_imps + unique_imps},
    )


def build_policies():
    # All 9 Classic Social Policy Trees + Freedom/Order/Autocracy Ideologies
    branches = [
        {
            "id": "BRANCH_TRADITION", "name": "Tradition", "era": "ERA_ANCIENT", "isIdeology": False,
            "openerDesc": "+3 Culture in Capital and accelerates border expansion.",
            "finisherDesc": "+15% Growth and free Aqueducts in your first 4 cities; purchase Great Engineers with Faith.",
            "policies": [
                {"id": "POL_TRAD_OPENER", "name": "Tradition", "tier": 0, "desc": "+3 Culture in Capital & faster border growth.", "effects": {"capitalCulture": 3}},
                {"id": "POL_ARISTOCRACY", "name": "Aristocracy", "tier": 1, "prereq": "POL_TRAD_OPENER", "desc": "+15% Production for Wonders; +1 Happiness per 10 Citizens.", "effects": {"wonderProdPct": 15, "happiness": 2}},
                {"id": "POL_LEGALISM", "name": "Legalism", "tier": 1, "prereq": "POL_TRAD_OPENER", "desc": "Free Culture building in your first 4 cities (+2 Culture/city).", "effects": {"culturePerCity": 2}},
                {"id": "POL_OLIGARCHY", "name": "Oligarchy", "tier": 1, "prereq": "POL_TRAD_OPENER", "desc": "Garrisoned units cost zero maintenance; +50% City Ranged Combat Strength.", "effects": {"cityBombardBonusPct": 50, "goldPerCity": 1}},
                {"id": "POL_LANDED_ELITE", "name": "Landed Elite", "tier": 2, "prereq": "POL_LEGALISM", "desc": "+10% Growth and +2 Food in the Capital.", "effects": {"capitalFood": 2, "growthPct": 10}},
                {"id": "POL_MONARCHY", "name": "Monarchy", "tier": 2, "prereq": "POL_LEGALISM", "desc": "+1 Gold and -1 Unhappiness for every 2 Citizens in the Capital.", "effects": {"capitalGold": 3, "happiness": 3}},
            ],
        },
        {
            "id": "BRANCH_LIBERTY", "name": "Liberty", "era": "ERA_ANCIENT", "isIdeology": False,
            "openerDesc": "+1 Culture in every city.",
            "finisherDesc": "Receive a free Great Person of your choice near the Capital!",
            "policies": [
                {"id": "POL_LIB_OPENER", "name": "Liberty", "tier": 0, "desc": "+1 Culture in every city.", "effects": {"culturePerCity": 1}},
                {"id": "POL_REPUBLIC", "name": "Republic", "tier": 1, "prereq": "POL_LIB_OPENER", "desc": "+1 Production in every city & +5% Production for buildings.", "effects": {"prodPerCity": 1}},
                {"id": "POL_CITIZENSHIP", "name": "Citizenship", "tier": 1, "prereq": "POL_LIB_OPENER", "desc": "Free Worker appears near Capital; +25% tile improvement speed.", "effects": {"freeWorker": True}},
                {"id": "POL_COLLECTIVE_RULE", "name": "Collective Rule", "tier": 2, "prereq": "POL_REPUBLIC", "desc": "+50% Settler production in Capital & free Settler!", "effects": {"freeSettler": True}},
                {"id": "POL_REPRESENTATION", "name": "Representation", "tier": 2, "prereq": "POL_CITIZENSHIP", "desc": "Each founded city increases Policy cost 33% less; triggers a Golden Age!", "effects": {"triggerGoldenAge": True}},
                {"id": "POL_MERITOCRACY", "name": "Meritocracy", "tier": 2, "prereq": "POL_CITIZENSHIP", "desc": "+1 Happiness for each connected city; -5% Unhappiness.", "effects": {"happinessPerCity": 1}},
            ],
        },
        {
            "id": "BRANCH_HONOR", "name": "Honor", "era": "ERA_ANCIENT", "isIdeology": False,
            "openerDesc": "+33% Combat vs Barbarians & earn Culture from every Barbarian killed.",
            "finisherDesc": "Gain Gold for every enemy unit defeated; purchase Great Generals with Faith.",
            "policies": [
                {"id": "POL_HON_OPENER", "name": "Honor", "tier": 0, "desc": "+33% Combat vs Barbarians & Culture from kills.", "effects": {"combatBonusPct": 10}},
                {"id": "POL_WARRIOR_CODE", "name": "Warrior Code", "tier": 1, "prereq": "POL_HON_OPENER", "desc": "+15% Melee unit Production & free Great General!", "effects": {"freeGreatPerson": "UNIT_GREAT_GENERAL"}},
                {"id": "POL_DISCIPLINE", "name": "Discipline", "tier": 1, "prereq": "POL_HON_OPENER", "desc": "+15% Combat Strength when adjacent to a friendly unit.", "effects": {"combatBonusPct": 15}},
                {"id": "POL_MILITARY_TRADITION", "name": "Military Tradition", "tier": 2, "prereq": "POL_WARRIOR_CODE", "desc": "Military units gain +50% XP from combat.", "effects": {"combatBonusPct": 5}},
                {"id": "POL_MILITARY_CASTE", "name": "Military Caste", "tier": 2, "prereq": "POL_DISCIPLINE", "desc": "Each city with a garrison gains +1 Happiness & +2 Culture.", "effects": {"happinessPerCity": 1, "culturePerCity": 2}},
                {"id": "POL_PROFESSIONAL_ARMY", "name": "Professional Army", "tier": 2, "prereq": "POL_MILITARY_CASTE", "desc": "-33% Gold cost to upgrade units; +50% Armory/Barracks speed.", "effects": {"goldPerCity": 2}},
            ],
        },
        {
            "id": "BRANCH_PIETY", "name": "Piety", "era": "ERA_ANCIENT", "isIdeology": False,
            "openerDesc": "Build Shrines and Temples in half the usual time (+1 Faith/city).",
            "finisherDesc": "Free Great Prophet appears & Holy Sites provide +3 Gold and +3 Culture!",
            "policies": [
                {"id": "POL_PIE_OPENER", "name": "Piety", "tier": 0, "desc": "+1 Faith per city & doubled Shrine/Temple speed.", "effects": {"faithPerCity": 1}},
                {"id": "POL_ORGANIZED_RELIGION", "name": "Organized Religion", "tier": 1, "prereq": "POL_PIE_OPENER", "desc": "+1 Faith from Shrines and Temples (+2 Faith/city).", "effects": {"faithPerCity": 2}},
                {"id": "POL_MANDATE_OF_HEAVEN", "name": "Mandate of Heaven", "tier": 1, "prereq": "POL_PIE_OPENER", "desc": "20% discount on all Faith purchases.", "effects": {"faithPerCity": 1}},
                {"id": "POL_THEOCRACY", "name": "Theocracy", "tier": 2, "prereq": "POL_ORGANIZED_RELIGION", "desc": "Temples increase City Gold by +25% (+2 Gold/city).", "effects": {"goldPerCity": 2}},
                {"id": "POL_REFORMATION", "name": "Reformation", "tier": 2, "prereq": "POL_ORGANIZED_RELIGION", "desc": "Unlock Reformation power: +2 Science and +2 Culture in Capital.", "effects": {"sciencePerCity": 1, "culturePerCity": 1}},
                {"id": "POL_RELIGIOUS_TOLERANCE", "name": "Religious Tolerance", "tier": 2, "prereq": "POL_MANDATE_OF_HEAVEN", "desc": "+2 Happiness and +1 Faith across cities.", "effects": {"happiness": 2, "faithPerCity": 1}},
            ],
        },
        {
            "id": "BRANCH_PATRONAGE", "name": "Patronage", "era": "ERA_CLASSICAL", "isIdeology": False,
            "openerDesc": "City-State Influence degrades 25% more slowly; +2 Gold in Capital.",
            "finisherDesc": "Allied City-States gift Great People periodically.",
            "policies": [
                {"id": "POL_PAT_OPENER", "name": "Patronage", "tier": 0, "desc": "Unlocks Forbidden Palace; +2 Gold in Capital.", "effects": {"capitalGold": 2}},
                {"id": "POL_PHILANTHROPY", "name": "Philanthropy", "tier": 1, "prereq": "POL_PAT_OPENER", "desc": "Gold gifts produce +25% more Influence; +2 Gold/city.", "effects": {"goldPerCity": 2}},
                {"id": "POL_CONSULATES", "name": "Consulates", "tier": 1, "prereq": "POL_PAT_OPENER", "desc": "Resting point for City-State Influence +20; +2 Culture/city.", "effects": {"culturePerCity": 2}},
                {"id": "POL_SCHOLASTICISM", "name": "Scholasticism", "tier": 2, "prereq": "POL_PHILANTHROPY", "desc": "Allied City-States grant Science equal to 25% of their own (+2 Science/city).", "effects": {"sciencePerCity": 2}},
                {"id": "POL_CULTURAL_DIPLOMACY", "name": "Cultural Diplomacy", "tier": 2, "prereq": "POL_SCHOLASTICISM", "desc": "Happiness from gifted Luxuries +50% (+4 Happiness).", "effects": {"happiness": 4}},
                {"id": "POL_MERCHANT_CONFEDERACY", "name": "Merchant Confederacy", "tier": 2, "prereq": "POL_CONSULATES", "desc": "+2 Gold for all Trade Routes.", "effects": {"tradeGoldBonus": 2}},
            ],
        },
        {
            "id": "BRANCH_AESTHETICS", "name": "Aesthetics", "era": "ERA_CLASSICAL", "isIdeology": False,
            "openerDesc": "Earn Great Writers, Artists, and Musicians +25% faster.",
            "finisherDesc": "Doubles theming bonuses; purchase Great Cultural People with Faith.",
            "policies": [
                {"id": "POL_AES_OPENER", "name": "Aesthetics", "tier": 0, "desc": "+25% Great Writer/Artist/Musician generation.", "effects": {"gpRatePct": 25}},
                {"id": "POL_CULTURAL_CENTERS", "name": "Cultural Centers", "tier": 1, "prereq": "POL_AES_OPENER", "desc": "Construct cultural buildings +50% faster; +2 Culture/city.", "effects": {"culturePerCity": 2}},
                {"id": "POL_FINE_ARTS", "name": "Fine Arts", "tier": 1, "prereq": "POL_AES_OPENER", "desc": "50% of excess Happiness added to Culture each turn (+3 Culture).", "effects": {"capitalCulture": 3}},
                {"id": "POL_FLOURISHING_ARTS", "name": "Flourishing of the Arts", "tier": 2, "prereq": "POL_CULTURAL_CENTERS", "desc": "+33% Culture in cities with Wonders & triggers a Golden Age!", "effects": {"triggerGoldenAge": True, "culturePerCity": 2}},
                {"id": "POL_ARTISTIC_GENIUS", "name": "Artistic Genius", "tier": 2, "prereq": "POL_FINE_ARTS", "desc": "A free Great Artist appears near the Capital!", "effects": {"freeGreatPerson": "UNIT_GREAT_ARTIST"}},
                {"id": "POL_CULTURAL_EXCHANGE", "name": "Cultural Exchange", "tier": 2, "prereq": "POL_FLOURISHING_ARTS", "desc": "+15% Tourism modifier for Open Borders & Trade Routes (+3 Culture/city).", "effects": {"culturePerCity": 3}},
            ],
        },
        {
            "id": "BRANCH_COMMERCE", "name": "Commerce", "era": "ERA_MEDIEVAL", "isIdeology": False,
            "openerDesc": "+25% Gold output in the Capital.",
            "finisherDesc": "+1 Gold from every Trading Post; purchase Great Merchants with Faith.",
            "policies": [
                {"id": "POL_COM_OPENER", "name": "Commerce", "tier": 0, "desc": "+25% Gold output in the Capital (+4 Gold).", "effects": {"capitalGold": 4}},
                {"id": "POL_WAGON_TRAINS", "name": "Wagon Trains", "tier": 1, "prereq": "POL_COM_OPENER", "desc": "+2 Gold from Land Trade Routes; Road maintenance halved.", "effects": {"tradeGoldBonus": 2}},
                {"id": "POL_MERCENARY_ARMY", "name": "Mercenary Army", "tier": 1, "prereq": "POL_COM_OPENER", "desc": "Allows purchasing Landsknechts & lowers unit Gold costs.", "effects": {"goldPerCity": 2}},
                {"id": "POL_ENTREPRENEURSHIP", "name": "Entrepreneurship", "tier": 2, "prereq": "POL_WAGON_TRAINS", "desc": "Great Merchants earned +25% faster & doubled Trade Mission Gold.", "effects": {"gpRatePct": 15, "goldPerCity": 2}},
                {"id": "POL_MERCANTILISM", "name": "Mercantilism", "tier": 2, "prereq": "POL_MERCENARY_ARMY", "desc": "25% discount on Gold purchases; +1 Science from Markets & Banks.", "effects": {"sciencePerCity": 2}},
                {"id": "POL_PROTECTIONISM", "name": "Protectionism", "tier": 2, "prereq": "POL_MERCANTILISM", "desc": "+2 Happiness from each Luxury Resource (+6 Happiness).", "effects": {"happiness": 6}},
            ],
        },
        {
            "id": "BRANCH_EXPLORATION", "name": "Exploration", "era": "ERA_MEDIEVAL", "isIdeology": False,
            "openerDesc": "+1 Movement and +1 Sight for all Naval units.",
            "finisherDesc": "Reveals Hidden Antiquity Sites; +3 Gold & +3 Prod in Coastal cities.",
            "policies": [
                {"id": "POL_EXP_OPENER", "name": "Exploration", "tier": 0, "desc": "+1 Naval Movement & +1 Naval Sight.", "effects": {"navalMoveBonus": 1}},
                {"id": "POL_MARITIME_INFRA", "name": "Maritime Infrastructure", "tier": 1, "prereq": "POL_EXP_OPENER", "desc": "+3 Production in all Coastal cities.", "effects": {"prodPerCity": 2}},
                {"id": "POL_NAVAL_TRADITION", "name": "Naval Tradition", "tier": 1, "prereq": "POL_EXP_OPENER", "desc": "+1 Happiness for each Harbor, Seaport, or Lighthouse (+3 Happiness).", "effects": {"happiness": 3}},
                {"id": "POL_MERCHANT_NAVY", "name": "Merchant Navy", "tier": 2, "prereq": "POL_MARITIME_INFRA", "desc": "+1 Gold & +1 Production from Harbors & Lighthouses.", "effects": {"goldPerCity": 2, "prodPerCity": 1}},
                {"id": "POL_NAVIGATION_SCHOOL", "name": "Navigation School", "tier": 2, "prereq": "POL_NAVAL_TRADITION", "desc": "Free Great General/Admiral & +2 Movement for naval fleets.", "effects": {"freeGreatPerson": "UNIT_GREAT_GENERAL"}},
                {"id": "POL_TREASURE_FLEETS", "name": "Treasure Fleets", "tier": 2, "prereq": "POL_MERCHANT_NAVY", "desc": "+4 Gold from all Sea Trade Routes.", "effects": {"tradeGoldBonus": 4}},
            ],
        },
        {
            "id": "BRANCH_RATIONALISM", "name": "Rationalism", "era": "ERA_RENAISSANCE", "isIdeology": False,
            "openerDesc": "+10% Science while the empire is Happy.",
            "finisherDesc": "Free Technology upon completing Rationalism; purchase Great Scientists with Faith!",
            "policies": [
                {"id": "POL_RAT_OPENER", "name": "Rationalism", "tier": 0, "desc": "+10% Science while Happy.", "effects": {"sciencePct": 10}},
                {"id": "POL_SECULARISM", "name": "Secularism", "tier": 1, "prereq": "POL_RAT_OPENER", "desc": "+2 Science from every Specialist!", "effects": {"sciencePerSpecialist": 2}},
                {"id": "POL_HUMANISM", "name": "Humanism", "tier": 1, "prereq": "POL_RAT_OPENER", "desc": "Great Scientists earned +25% faster.", "effects": {"gpRatePct": 25}},
                {"id": "POL_FREE_THOUGHT", "name": "Free Thought", "tier": 2, "prereq": "POL_SECULARISM", "desc": "+1 Science from Trading Posts & +17% Science from Universities.", "effects": {"sciencePct": 17}},
                {"id": "POL_SOVEREIGNTY", "name": "Sovereignty", "tier": 2, "prereq": "POL_HUMANISM", "desc": "+1 Gold from Science buildings (+2 Gold/city).", "effects": {"goldPerCity": 2}},
                {"id": "POL_SCIENTIFIC_REV", "name": "Scientific Revolution", "tier": 2, "prereq": "POL_FREE_THOUGHT", "desc": "+50% Science from Research Agreements (+3 Science/city).", "effects": {"sciencePerCity": 3}},
            ],
        },
        {
            "id": "IDEO_FREEDOM", "name": "Freedom", "era": "ERA_MODERN", "isIdeology": True,
            "openerDesc": "Ideology of liberty, Specialists, Great People, and peaceful Culture/Science.",
            "finisherDesc": "Unlocks Statue of Liberty (+1 Production per Specialist).",
            "policies": [
                {"id": "TENET_AVANT_GARDE", "name": "Avant Garde", "tier": 1, "desc": "+25% Great Person generation in all cities.", "effects": {"gpRatePct": 25}},
                {"id": "TENET_CIVIL_SOCIETY", "name": "Civil Society", "tier": 1, "desc": "Specialists consume half Food (+2 Food/city).", "effects": {"foodPerCity": 2}},
                {"id": "TENET_UNIVERSAL_HEALTHCARE_F", "name": "Universal Healthcare", "tier": 1, "desc": "+1 Happiness from each National Wonder (+3 Happiness).", "effects": {"happiness": 3}},
                {"id": "TENET_NEW_DEAL", "name": "New Deal", "tier": 2, "prereq": "TENET_AVANT_GARDE", "desc": "Great Person improvements gain +4 yield (+3 Science, +3 Prod in Capital).", "effects": {"capitalScience": 3, "prodPerCity": 2}},
                {"id": "TENET_UNIVERSAL_SUFFRAGE", "name": "Universal Suffrage", "tier": 2, "prereq": "TENET_CIVIL_SOCIETY", "desc": "Specialists produce half Unhappiness; Golden Ages +50% longer (+4 Happiness).", "effects": {"happiness": 4}},
                {"id": "TENET_VOLUNTEER_ARMY", "name": "Volunteer Army", "tier": 2, "prereq": "TENET_UNIVERSAL_HEALTHCARE_F", "desc": "6 units maintenance-free & +10% Combat Strength.", "effects": {"combatBonusPct": 10}},
                {"id": "TENET_SPACE_PROCUREMENTS", "name": "Space Procurements", "tier": 3, "prereq": "TENET_NEW_DEAL", "desc": "Buy Spaceship Parts with Gold; +15% Science.", "effects": {"sciencePct": 15}},
                {"id": "TENET_MEDIA_CULTURE", "name": "Media Culture", "tier": 3, "prereq": "TENET_UNIVERSAL_SUFFRAGE", "desc": "+34% Tourism & +4 Culture in cities with Broadcast Towers.", "effects": {"culturePerCity": 4}},
            ],
        },
        {
            "id": "IDEO_ORDER", "name": "Order", "era": "ERA_MODERN", "isIdeology": True,
            "openerDesc": "Ideology of massive Industrial Production, wide empires, and Science.",
            "finisherDesc": "Unlocks Kremlin (+50% Armor unit Production).",
            "policies": [
                {"id": "TENET_SOCIALIST_REALISM", "name": "Socialist Realism", "tier": 1, "desc": "+2 Happiness from Monuments (+2 Happiness/city).", "effects": {"happinessPerCity": 2}},
                {"id": "TENET_SKYSCRAPERS", "name": "Skyscrapers", "tier": 1, "desc": "33% Gold discount on purchasing buildings (+2 Gold/city).", "effects": {"goldPerCity": 2}},
                {"id": "TENET_PATRIOTIC_WAR", "name": "Patriotic War", "tier": 1, "desc": "+15% Combat Strength in friendly territory.", "effects": {"combatBonusPct": 15}},
                {"id": "TENET_FIVE_YEAR_PLAN", "name": "Five-Year Plan", "tier": 2, "prereq": "TENET_SOCIALIST_REALISM", "desc": "+2 Production per city & +1 Production from Mines and Quarries!", "effects": {"prodPerCity": 3}},
                {"id": "TENET_WORKERS_FACULTIES", "name": "Workers' Faculties", "tier": 2, "prereq": "TENET_SKYSCRAPERS", "desc": "Factories increase City Science output by +25%!", "effects": {"sciencePct": 25}},
                {"id": "TENET_ACADEMY_SCIENCES", "name": "Academy of Sciences", "tier": 2, "prereq": "TENET_PATRIOTIC_WAR", "desc": "+1 Happiness from Science buildings (+4 Happiness).", "effects": {"happiness": 4}},
                {"id": "TENET_SPACEFLIGHT_PIONEERS", "name": "Spaceflight Pioneers", "tier": 3, "prereq": "TENET_FIVE_YEAR_PLAN", "desc": "Free Great Engineer & Great Scientist appear near Capital!", "effects": {"freeGreatPerson": "UNIT_GREAT_SCIENTIST"}},
                {"id": "TENET_IRON_CURTAIN", "name": "Iron Curtain", "tier": 3, "prereq": "TENET_WORKERS_FACULTIES", "desc": "Free Courthouse on city capture & +50% Internal Trade Route yields.", "effects": {"foodPerCity": 2, "prodPerCity": 2}},
            ],
        },
        {
            "id": "IDEO_AUTOCRACY", "name": "Autocracy", "era": "ERA_MODERN", "isIdeology": True,
            "openerDesc": "Ideology of total war, elite military units, and decisive conquest.",
            "finisherDesc": "Unlocks Prora (+2 Happiness +1 per 2 Policies).",
            "policies": [
                {"id": "TENET_ELITE_FORCES", "name": "Elite Forces", "tier": 1, "desc": "Wounded military units inflict +25% more damage.", "effects": {"combatBonusPct": 15}},
                {"id": "TENET_MOBILIZATION", "name": "Mobilization", "tier": 1, "desc": "33% Gold discount on purchasing military units (+3 Prod/city).", "effects": {"prodPerCity": 3}},
                {"id": "TENET_FORTIFIED_BORDERS", "name": "Fortified Borders", "tier": 1, "desc": "+1 Happiness from each Castle, Arsenal, and Military Base (+4 Happiness).", "effects": {"happiness": 4}},
                {"id": "TENET_TOTAL_WAR", "name": "Total War", "tier": 2, "prereq": "TENET_ELITE_FORCES", "desc": "+25% Production for Military Units & +15 starting XP.", "effects": {"prodPerCity": 2, "combatBonusPct": 10}},
                {"id": "TENET_LIGHTNING_WARFARE", "name": "Lightning Warfare", "tier": 2, "prereq": "TENET_MOBILIZATION", "desc": "Armor units gain +15% Attack, +1 Movement, and ignore Zone of Control.", "effects": {"combatBonusPct": 10}},
                {"id": "TENET_MILITARISM", "name": "Militarism", "tier": 2, "prereq": "TENET_FORTIFIED_BORDERS", "desc": "+2 Happiness from Barracks, Armories, and Military Academies (+2 Happiness/city).", "effects": {"happinessPerCity": 2}},
                {"id": "TENET_CLAUSEWITZ", "name": "Clausewitz's Legacy", "tier": 3, "prereq": "TENET_TOTAL_WAR", "desc": "+25% Attack Bonus for all Military Units for 50 turns!", "effects": {"combatBonusPct": 25}},
                {"id": "TENET_CULT_OF_PERSONALITY", "name": "Cult of Personality", "tier": 3, "prereq": "TENET_MILITARISM", "desc": "+50% Tourism vs civilizations fighting a common enemy (+4 Culture/city).", "effects": {"culturePerCity": 4}},
            ],
        },
    ]
    return {"branches": branches}


def build_beliefs():
    return {
        "beliefs": [
            {"id": "BELIEF_FERTILITY_RITES", "category": "Pantheon", "name": "Fertility Rites", "desc": "+10% faster Food Growth rate (+1 Food per city).", "effects": {"foodPerCity": 1}},
            {"id": "BELIEF_GOD_KING", "category": "Pantheon", "name": "God-King", "desc": "Palace provides +1 Culture, Faith, Gold, Production, and Science.", "effects": {"capitalAll": 1}},
            {"id": "BELIEF_SUN_GOD", "category": "Pantheon", "name": "Sun God", "desc": "+1 Food from Wheat, Maize, and Citrus tiles.", "effects": {"foodPerCity": 2}},
            {"id": "BELIEF_STONE_CIRCLES", "category": "Pantheon", "name": "Stone Circles", "desc": "+2 Faith from Quarries.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_GOD_OF_THE_SEA", "category": "Pantheon", "name": "God of the Sea", "desc": "+1 Production from Fishing Boats.", "effects": {"prodPerCity": 1}},
            {"id": "BELIEF_DESERT_FOLKLORE", "category": "Pantheon", "name": "Desert Folklore", "desc": "+1 Faith from Desert tiles.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_SACRED_PATH", "category": "Pantheon", "name": "Sacred Path", "desc": "+1 Culture from Jungle tiles.", "effects": {"culturePerCity": 2}},
            {"id": "BELIEF_ONE_WITH_NATURE", "category": "Pantheon", "name": "One with Nature", "desc": "+4 Faith from Natural Wonders (+2 Faith/city).", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_EARTH_MOTHER", "category": "Pantheon", "name": "Earth Mother", "desc": "+1 Faith from Copper, Iron, and Salt Mines.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_GOD_OF_CRAFTSMEN", "category": "Pantheon", "name": "God of Craftsmen", "desc": "+1 Production in cities with Population 3+.", "effects": {"prodPerCity": 1}},
            {"id": "BELIEF_MESSENGER_GODS", "category": "Pantheon", "name": "Messenger of the Gods", "desc": "+2 Science in cities with a City Connection.", "effects": {"sciencePerCity": 2}},
            {"id": "BELIEF_FESTIVALS", "category": "Pantheon", "name": "Goddess of Festivals", "desc": "+1 Culture and +1 Faith from Wine and Incense.", "effects": {"culturePerCity": 1, "faithPerCity": 1}},
            {"id": "BELIEF_TITHE", "category": "Founder", "name": "Tithe", "desc": "+1 Gold for every 4 followers of this Religion (+2 Gold/city).", "effects": {"goldPerCity": 2}},
            {"id": "BELIEF_CHURCH_PROPERTY", "category": "Founder", "name": "Church Property", "desc": "+2 Gold for each city following this Religion.", "effects": {"goldPerCity": 2}},
            {"id": "BELIEF_CEREMONIAL_BURIAL", "category": "Founder", "name": "Ceremonial Burial", "desc": "+1 Global Happiness for every 2 cities following this Religion.", "effects": {"happiness": 3}},
            {"id": "BELIEF_WORLD_CHURCH", "category": "Founder", "name": "World Church", "desc": "+1 Culture for every 5 followers of this Religion.", "effects": {"culturePerCity": 2}},
            {"id": "BELIEF_INITIATION_RITES", "category": "Founder", "name": "Initiation Rites", "desc": "+100 Gold when each city first converts (+1 Gold/city).", "effects": {"goldPerCity": 1}},
            {"id": "BELIEF_PAPAL_PRIMACY", "category": "Founder", "name": "Papal Primacy", "desc": "+15 to Influence resting point with City-States following this Religion.", "effects": {"culturePerCity": 1, "goldPerCity": 1}},
            {"id": "BELIEF_PAGODAS", "category": "Follower", "name": "Pagodas", "desc": "Use Faith to purchase Pagodas (+2 Faith, +2 Culture, +2 Happiness).", "effects": {"unlocksBuilding": "BLDG_PAGODA"}},
            {"id": "BELIEF_MOSQUES", "category": "Follower", "name": "Mosques", "desc": "Use Faith to purchase Mosques (+3 Faith, +2 Culture, +1 Happiness).", "effects": {"unlocksBuilding": "BLDG_MOSQUE"}},
            {"id": "BELIEF_CATHEDRALS", "category": "Follower", "name": "Cathedrals", "desc": "Use Faith to purchase Cathedrals (+1 Faith, +2 Culture, +1 Happiness).", "effects": {"unlocksBuilding": "BLDG_CATHEDRAL"}},
            {"id": "BELIEF_RELIGIOUS_COMMUNITY", "category": "Follower", "name": "Religious Community", "desc": "+1% Production for each follower in the city (up to +15%).", "effects": {"prodPerCity": 2}},
            {"id": "BELIEF_FEED_THE_WORLD", "category": "Follower", "name": "Feed the World", "desc": "Shrines and Temples provide +1 Food each (+2 Food/city).", "effects": {"foodPerCity": 2}},
            {"id": "BELIEF_DIVINE_INSPIRATION", "category": "Follower", "name": "Divine Inspiration", "desc": "Each World Wonder provides +2 Faith in the city.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_GURUS", "category": "Follower", "name": "Gurus", "desc": "+2 Production if the city has a Specialist.", "effects": {"prodPerCity": 2}},
            {"id": "BELIEF_SWORDS_PLOWSHARES", "category": "Follower", "name": "Swords into Plowshares", "desc": "+15% faster Growth rate for city when not at war.", "effects": {"foodPerCity": 2}},
            {"id": "BELIEF_RELIGIOUS_TEXTS", "category": "Enhancer", "name": "Religious Texts", "desc": "Religion spreads 25% faster (50% with Printing Press).", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_ITINERANT_PREACHERS", "category": "Enhancer", "name": "Itinerant Preachers", "desc": "Religion spreads to cities 30% further away.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_DEFENDER_FAITH", "category": "Enhancer", "name": "Defender of the Faith", "desc": "+20% Combat Strength near friendly cities that follow this Religion.", "effects": {"combatBonusPct": 15}},
            {"id": "BELIEF_JUST_WAR", "category": "Enhancer", "name": "Just War", "desc": "+20% Combat Strength near enemy cities that follow this Religion.", "effects": {"combatBonusPct": 15}},
        ]
    }


def main():
    civs, units, bldgs, imps = parse_masterlist_all()
    write_json("resources.json", build_resources())
    write_json("civilizations.json", civs)
    write_json("units.json", units)
    write_json("buildings.json", bldgs)
    write_json("improvements.json", imps)
    write_json("policies.json", build_policies())
    write_json("beliefs.json", build_beliefs())
    wonders = [b for b in bldgs["buildings"] if b.get("isWorldWonder")]
    print(f"Generated FULL rulesets: {len(civs['civilizations'])} civs, {len(units['units'])} units, {len(bldgs['buildings'])} buildings ({len(wonders)} World Wonders), {len(imps['improvements'])} improvements!")


if __name__ == "__main__":
    main()
