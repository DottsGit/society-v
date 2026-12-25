#!/usr/bin/env python3
"""
Society V - Complete Brave New World + Lekmod v35.4 Ruleset Generator
Generates all complete JSON data tables:
  - resources.json (36 resources incl. Coal, Oil, Aluminum, Uranium)
  - civilizations.json (all 43 civilizations with authentic leaders, colors, cities, and structured trait modifiers)
  - units.json (all 8-era standard units, civilians, trade units, Great People, and Unique Units)
  - buildings.json (all 8-era buildings, specialist slots, Unique Buildings, National Wonders & World Wonders)
  - policies.json (all 9 Social Policy trees with Opener + 5 Tenets + Finisher, plus Freedom/Order/Autocracy Ideologies)
  - beliefs.json (Pantheons, Founder, Follower, and Enhancer religious beliefs)
"""
import json
from pathlib import Path

OUT_DIR = Path(__file__).resolve().parent.parent / "Content" / "Data" / "Ruleset"
OUT_DIR.mkdir(parents=True, exist_ok=True)


def write_json(name, obj):
    (OUT_DIR / name).write_text(json.dumps(obj, indent=2) + "\n", encoding="utf-8")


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


def build_civilizations():
    # All 43 Complete Civilizations with authentic colors, leaders, city names, and structured live gameplay modifiers!
    civs = [
        ("CIV_ROME", "Rome", "Augustus Caesar", "Glory of Rome", "+25% Production towards Buildings that already exist in the Capital.", "#6B2485", "#F2C94C",
         ["Rome", "Antium", "Cumae", "Neapolis", "Ravenna", "Arretium", "Mediolanum", "Arpinum"], {"capitalBuildingProdBonusPercent": 25}),
        ("CIV_EGYPT", "Egypt", "Ramesses II", "Monument Builders", "+15% Production towards World Wonders and National Wonders.", "#E5B928", "#3C2868",
         ["Thebes", "Memphis", "Heliopolis", "Elephantine", "Alexandria", "Pi-Ramesses", "Giza", "Byblos"], {"wonderProdBonusPercent": 15}),
        ("CIV_GREECE", "Greece", "Alexander", "Hellenic League", "City-State Influence degrades half as slowly and recovers twice as fast.", "#E8EEF2", "#1F6FB2",
         ["Athens", "Sparta", "Corinth", "Argos", "Knossos", "Mycenae", "Pharsalos", "Ephesus"], {"cityStateBonus": 2}),
        ("CIV_BABYLON", "Babylon", "Nebuchadnezzar II", "Ingenuity", "Receive a free Great Scientist at Philosophy. Earn Great Scientists +25% faster.", "#283E56", "#53D8E6",
         ["Babylon", "Akkad", "Dur-Kurigalzu", "Nippur", "Borsippa", "Sippar", "Opis", "Mari"], {"freeGreatScientistTech": "TECH_PHILOSOPHY", "greatScientistRateBonusPercent": 25}),
        ("CIV_PERSIA", "Persia", "Darius I", "Achaemenid Legacy", "Golden Ages last +50% longer. During a Golden Age, units gain +1 Movement and +10% Combat Strength.", "#B8292F", "#F4C242",
         ["Persepolis", "Pasargadae", "Susa", "Ecbatana", "Tarsus", "Gordium", "Bactra", "Sardis"], {"goldenAgeDurationBonusPercent": 50, "goldenAgeMoveBonus": 1}),
        ("CIV_CARTHAGE", "Carthage", "Dido", "Phoenician Heritage", "Coastal Cities receive a free Harbor. Units may cross mountains from Turn 0.", "#F0ECE4", "#5C2A6E",
         ["Carthage", "Utique", "Hippo Regius", "Gades", "Saguntum", "Carthago Nova", "Panormus", "Lilybaeum"], {"canCrossMountains": True, "freeHarborCoastal": True}),
        ("CIV_AMERICA", "America", "Washington", "Manifest Destiny", "All land military units have +1 Sight. 50% discount when purchasing tiles.", "#1F3B73", "#ECEFF4",
         ["Washington", "New York", "Boston", "Philadelphia", "Atlanta", "Chicago", "Seattle", "San Francisco"], {"extraSight": 1, "tilePurchaseDiscountPercent": 50}),
        ("CIV_ARABIA", "Arabia", "Harun al-Rashid", "Ships of the Desert", "Caravans gain +50% range. Oil resources are doubled and trade routes yield +2 Gold.", "#2A6B34", "#C8F060",
         ["Mecca", "Medina", "Damascus", "Baghdad", "Najran", "Kufah", "Basra", "Khurasan"], {"extraTradeRouteGold": 2, "doubleStrategicResources": True}),
        ("CIV_ASSYRIA", "Assyria", "Ashurbanipal", "Treasures of Nineveh", "Gain a free Science burst when conquering an enemy city.", "#D8B85C", "#422C18",
         ["Assur", "Nineveh", "Nimrud", "Dur-Sharrukin", "Harran", "Kar-Tukulti-Ninurta", "Arbela", "Qatna"], {"combatBonusVsCities": 10}),
        ("CIV_AUSTRIA", "Austria", "Maria Theresa", "Diplomatic Marriage", "Bonus Gold & Great People generation in allied cities.", "#C8242C", "#F6F6F6",
         ["Vienna", "Salzburg", "Graz", "Linz", "Bregenz", "Innsbruck", "Klagenfurt", "Villach"], {"greatPersonRateBonusPercent": 15}),
        ("CIV_AZTEC", "Aztec", "Montezuma", "Sacrificial Captives", "Gain Culture for the empire from every enemy unit killed.", "#A02418", "#5AE0B2",
         ["Tenochtitlan", "Teotihuacan", "Tlatelolco", "Texcoco", "Tlaxcala", "Calixtlahuaca", "Xochicalco", "Tlacopan"], {"cultureFromKillsPercent": 100}),
        ("CIV_BRAZIL", "Brazil", "Pedro II", "Carnival", "Tourism output is +100% and Great Writers/Artists/Musicians earn +50% faster during Golden Ages.", "#268C32", "#F4D026",
         ["Rio de Janeiro", "Sao Paulo", "Salvador", "Brasilia", "Fortaleza", "Belo Horizonte", "Manaus", "Curitiba"], {"greatPersonRateBonusPercent": 20}),
        ("CIV_BYZANTIUM", "Byzantium", "Theodora", "Patriarchate of Constantinople", "Choose one extra Belief when founding a Religion. +1 Faith in Capital.", "#662888", "#8AD8F4",
         ["Constantinople", "Adrianople", "Nicaea", "Antioch", "Varna", "Ohrid", "Nicopolis", "Trebizond"], {"extraCapitalFaith": 2}),
        ("CIV_CELTS", "Celts", "Boudicca", "Druidic Lore", "+1 Faith per city with an adjacent unimproved Forest (+2 Faith with 3+ Forests).", "#1D5E32", "#7CE88C",
         ["Edinburgh", "Dublin", "Cardiff", "Truro", "Nantes", "Douglas", "Glasgow", "Cork"], {"extraFaithFromForest": 2}),
        ("CIV_CHINA", "China", "Wu Zetian", "Art of War", "Great General combat bonus increased by +15%, and spawn rate +50%.", "#26783C", "#F2F4F0",
         ["Beijing", "Shanghai", "Guangzhou", "Nanjing", "Xian", "Chengdu", "Hangzhou", "Tianjin"], {"greatPersonRateBonusPercent": 15, "combatBonusPercent": 10}),
        ("CIV_DENMARK", "Denmark", "Harald Bluetooth", "Viking Fury", "Embarked units have +1 Movement and pay only 1 MP to disembark; pillaging costs zero MP.", "#7A2024", "#D8C288",
         ["Copenhagen", "Aarhus", "Kaupang", "Ribe", "Viborg", "Tunsberg", "Roskilde", "Hedeby"], {"extraNavalMove": 1}),
        ("CIV_ENGLAND", "England", "Elizabeth", "Sun Never Sets", "+2 Movement for all Naval units. Receive 1 extra Spy.", "#8E1A22", "#F0ECE8",
         ["London", "York", "Nottingham", "Hastings", "Canterbury", "Coventry", "Warwick", "Newcastle"], {"extraNavalMove": 2}),
        ("CIV_ETHIOPIA", "Ethiopia", "Haile Selassie", "Spirit of Adwa", "+20% Combat Strength when fighting civilizations with more cities.", "#18462A", "#D42828",
         ["Addis Ababa", "Harar", "Adwa", "Lalibela", "Gondar", "Axum", "Dire Dawa", "Bahir Dar"], {"combatBonusVsLarger": 20}),
        ("CIV_FRANCE", "France", "Napoleon", "City of Light", "Museum and World Wonder theming bonuses doubled in Capital. +2 Culture per city.", "#224694", "#F2D450",
         ["Paris", "Orleans", "Lyon", "Troyes", "Tours", "Marseilles", "Chartres", "Avignon"], {"freeCulturePerCity": 2}),
        ("CIV_GERMANY", "Germany", "Bismarck", "Furor Teutonicus", "Clearing a Barbarian Encampment grants +25 Gold and a chance to convert the unit; -25% unit maintenance.", "#4A4E54", "#D8DCE2",
         ["Berlin", "Hamburg", "Munich", "Cologne", "Frankfurt", "Essen", "Dortmund", "Stuttgart"], {"unitMaintenanceDiscountPercent": 25}),
        ("CIV_HUNS", "The Huns", "Attila", "Scourge of God", "Start with Animal Husbandry. +1 Production per Pasture. Raze cities at double speed.", "#524634", "#C89862",
         ["Attila's Court", "Adrianople", "Sirmium", "Naissus", "Viminacium", "Aquileia", "Tarsus", "Margus"], {"pastureProdBonus": 1, "startingTech": "TECH_ANIMAL_HUSBANDRY"}),
        ("CIV_INCA", "Inca", "Pachacuti", "Great Andean Road", "Units ignore terrain costs on Hills. No maintenance for roads on Hills; half cost elsewhere.", "#D6A826", "#226846",
         ["Cusco", "Tiwanaku", "Machu", "Ollantaytambo", "Corihuayrachina", "Huamanga", "Vilcas", "Vilcabamba"], {"ignoreHillCost": True}),
        ("CIV_INDIA", "India", "Gandhi", "Population Growth", "Unhappiness from Population halved; extra Happiness scaling for tall cities.", "#2C882E", "#F4A426",
         ["Delhi", "Mumbai", "Vijayanagara", "Pataliputra", "Varanasi", "Agra", "Calcutta", "Lahore"], {"extraHappiness": 4}),
        ("CIV_INDONESIA", "Indonesia", "Gajah Mada", "Spice Islanders", "First 3 cities founded on separate continents provide unique Luxury Resources (+4 Happiness).", "#1C5C58", "#E6B846",
         ["Jakarta", "Surabaya", "Medan", "Makassar", "Trowulan", "Palembang", "Banjarmasin", "Denpasar"], {"extraHappiness": 3}),
        ("CIV_IROQUOIS", "Iroquois", "Hiawatha", "The Great Warpath", "Units move through Forest and Jungle in friendly territory as if they were Roads.", "#3A4E56", "#D2B888",
         ["Onondaga", "Osininka", "Grand River", "Akwesasne", "Buffalo Creek", "Brantford", "Montreal", "Geneseo"], {"forestProdBonus": 1}),
        ("CIV_JAPAN", "Japan", "Oda Nobunaga", "Bushido", "Units fight at full strength even when damaged. +1 Culture from Fishing Boats and Atolls.", "#F0ECE8", "#BC2028",
         ["Kyoto", "Osaka", "Tokyo", "Satsuma", "Kagoshima", "Nara", "Nagoya", "Izumo"], {"fightFullStrengthDamaged": True}),
        ("CIV_KOREA", "Korea", "Sejong", "Scholars of the Jade Hall", "+2 Science for all Specialists and Great Person tile improvements. Tech boost on Science buildings.", "#1C2E6E", "#D83034",
         ["Seoul", "Busan", "Jeonju", "Daegu", "Pyongyang", "Kaesong", "Suwon", "Gwangju"], {"sciencePerSpecialist": 2}),
        ("CIV_MAYA", "Maya", "Pacal", "The Long Count", "After researching Theology, receive a bonus Great Person every 394 years.", "#9C6A44", "#58D4C2",
         ["Palenque", "Tikal", "Chichen Itza", "Uxmal", "Tulum", "Copan", "Coba", "El Mirador"], {"greatPersonRateBonusPercent": 20}),
        ("CIV_MONGOLIA", "Mongolia", "Genghis Khan", "Mongol Terror", "+1 Movement for all Mounted units. +30% Combat Strength vs City-States.", "#6E241C", "#E88A24",
         ["Karakorum", "Beshbalik", "Turfan", "Hsia", "Old Sarai", "New Sarai", "Tabriz", "Tiflis"], {"mountedMoveBonus": 1}),
        ("CIV_MOROCCO", "Morocco", "Ahmad al-Mansur", "Gateway to Africa", "+3 Gold and +1 Culture for each Trade Route with a different civilization.", "#9E1E24", "#247644",
         ["Marrakech", "Rabat", "Fes", "Casablanca", "Tangier", "Salé", "Meknes", "Agadir"], {"extraTradeRouteGold": 3, "freeCulturePerCity": 1}),
        ("CIV_NETHERLANDS", "Netherlands", "William", "Dutch East India Company", "Retain 50% Happiness from traded Luxuries. +2 Gold per trade route.", "#E07418", "#F4F4F4",
         ["Amsterdam", "Rotterdam", "Utrecht", "Groningen", "Breda", "Nijmegen", "The Hague", "Haarlem"], {"extraHappiness": 2, "extraTradeRouteGold": 2}),
        ("CIV_OTTOMANS", "Ottomans", "Suleiman", "Barbary Corsairs", "Naval melee units have Prize Ships promotion; naval unit maintenance reduced by 66%.", "#226634", "#F2E6C0",
         ["Istanbul", "Edirne", "Ankara", "Bursa", "Konya", "Samsun", "Gaziantep", "Diyarbakir"], {"unitMaintenanceDiscountPercent": 20}),
        ("CIV_POLAND", "Poland", "Casimir III", "Solidarity", "Receive a free Social Policy whenever you advance to the next Era.", "#C4202C", "#1E1E22",
         ["Warsaw", "Krakow", "Lodz", "Wroclaw", "Gdansk", "Poznan", "Lublin", "Szczecin"], {"freePolicyPerEra": True}),
        ("CIV_POLYNESIA", "Polynesia", "Kamehameha", "Wayfinding", "Can embark and cross Oceans immediately. +1 Sight when embarked.", "#D47A20", "#E4D454",
         ["Honolulu", "Samoa", "Tonga", "Nuku Hiva", "Raiatea", "Aotearoa", "Tahiti", "Hilo"], {"earlyEmbarkation": True, "extraSight": 1}),
        ("CIV_PORTUGAL", "Portugal", "Maria I", "Mare Clausum", "Resource diversity grants twice as much Gold for Trade Routes.", "#F0F2F4", "#1A529E",
         ["Lisbon", "Porto", "Braga", "Coimbra", "Funchal", "Ponta Delgada", "Evora", "Faro"], {"extraTradeRouteGold": 4}),
        ("CIV_RUSSIA", "Russia", "Catherine", "Siberian Riches", "Strategic Resources provide +1 Production; Horse, Iron, and Uranium quantities are doubled.", "#D8A628", "#202024",
         ["Moscow", "St. Petersburg", "Novgorod", "Rostov", "Yaroslavl", "Yekaterinburg", "Yakutsk", "Vladivostok"], {"doubleStrategicResources": True, "strategicProdBonus": 1}),
        ("CIV_SHOSHONE", "Shoshone", "Pocatello", "Great Expanse", "Founded cities start with extra territory. Units receive +15% Combat Strength in friendly territory.", "#4A9E96", "#C89A58",
         ["Moson Kahni", "Te-Moak", "Agaidika", "Goshute", "Pohokwi", "Washakie", "Duck Valley", "Skull Valley"], {"extraTerritoryOnFound": True, "friendlyCombatBonusPercent": 15}),
        ("CIV_SIAM", "Siam", "Ramkhamhaeng", "Father Governs Children", "Food, Culture, and Faith from friendly City-States increased by 50%.", "#E8CA42", "#9A2424",
         ["Sukhothai", "Si Satchanalai", "Muang Saluang", "Lampang", "Phitsanulok", "Kamphaeng Phet", "Nakhon Chum", "Ayutthaya"], {"extraCapitalFood": 2, "freeCulturePerCity": 1}),
        ("CIV_SONGHAI", "Songhai", "Askia", "River Warlord", "Receive triple Gold from Barbarian Encampments and pillaging cities; land units gain Amphibious.", "#C8681E", "#482610",
         ["Gao", "Timbuktu", "Jenne", "Taghaza", "Tondibi", "Kumbi Saleh", "Kukya", "Walata"], {"tripleCampGold": True}),
        ("CIV_SPAIN", "Spain", "Isabella", "Seven Cities of Gold", "Gold bonus for discovering Natural Wonders; double yields from Natural Wonders.", "#8A1E24", "#F2C434",
         ["Madrid", "Barcelona", "Seville", "Cordoba", "Toledo", "Santiago", "Salamanca", "Murcia"], {"extraGoldPerTurn": 3}),
        ("CIV_SWEDEN", "Sweden", "Gustavus Adolphus", "Nobel Prize", "Generate +10% Great People for each Declaration of Friendship (+20% base GP rate).", "#2054A8", "#F4D428",
         ["Stockholm", "Sigtuna", "Helsinki", "Birka", "Uppsala", "Turku", "Gothenburg", "Malmo"], {"greatPersonRateBonusPercent": 20}),
        ("CIV_VENICE", "Venice", "Enrico Dandolo", "Serenissima", "Double the normal number of Trade Routes available. Receive a Merchant of Venice at Optics.", "#5E2682", "#F2CE42",
         ["Venice", "Murano", "Chioggia", "Verona", "Padua", "Treviso", "Vicenza", "Zara"], {"extraTradeRoutes": 2, "extraTradeRouteGold": 2}),
        ("CIV_ZULU", "Zulu", "Shaka", "Iklwa", "Melee units cost 50% less maintenance. All units require 25% less XP to earn promotions.", "#A67C32", "#1C1C1E",
         ["Ulundi", "uMgungundlovu", "Nobamba", "Bulawayo", "KwaDukuza", "Nongoma", "oNdini", "Nodwengu"], {"unitMaintenanceDiscountPercent": 50}),
    ]
    out = []
    for cid, name, leader, tname, tdesc, c1, c2, cities, mods in civs:
        out.append({
            "id": cid, "name": name, "leader": leader,
            "traitName": tname, "traitDescription": tdesc,
            "primaryColor": c1, "secondaryColor": c2,
            "cityNames": cities, "modifiers": mods,
        })
    return {"civilizations": out}


def build_units():
    # Complete 8-Era Unit Roster (Standard lines + Civilians + Trade + Great People + Unique Units!)
    units = [
        # Civilians & Trade & Religious
        {"id": "UNIT_SETTLER", "unitClass": "UNIT_SETTLER", "name": "Settler", "domain": "Land", "combatClass": "Civilian", "costQuick": 71, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "canFoundCity": True},
        {"id": "UNIT_WORKER", "unitClass": "UNIT_WORKER", "name": "Worker", "domain": "Land", "combatClass": "Civilian", "costQuick": 32, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "canBuildImprovements": True, "canBuildRoads": True},
        {"id": "UNIT_WORK_BOAT", "unitClass": "UNIT_WORK_BOAT", "name": "Work Boat", "domain": "Sea", "combatClass": "Civilian", "costQuick": 33, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "canBuildImprovements": True, "prereqTech": "TECH_SAILING"},
        {"id": "UNIT_CARAVAN", "unitClass": "UNIT_CARAVAN", "name": "Caravan", "domain": "Land", "combatClass": "Civilian", "costQuick": 50, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ANIMAL_HUSBANDRY"},
        {"id": "UNIT_CARGO_SHIP", "unitClass": "UNIT_CARGO_SHIP", "name": "Cargo Ship", "domain": "Sea", "combatClass": "Civilian", "costQuick": 67, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_SAILING"},
        {"id": "UNIT_MISSIONARY", "unitClass": "UNIT_MISSIONARY", "name": "Missionary", "domain": "Land", "combatClass": "Civilian", "costQuick": 134, "combatStrength": 0, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_PHILOSOPHY"},
        {"id": "UNIT_INQUISITOR", "unitClass": "UNIT_INQUISITOR", "name": "Inquisitor", "domain": "Land", "combatClass": "Civilian", "costQuick": 134, "combatStrength": 0, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_THEOLOGY"},

        # Great People (spawned via GPP, Faith, or Civ/Policy rewards; expendable for iconic GP actions!)
        {"id": "UNIT_GREAT_SCIENTIST", "unitClass": "UNIT_GREAT_SCIENTIST", "name": "Great Scientist", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_ENGINEER", "unitClass": "UNIT_GREAT_ENGINEER", "name": "Great Engineer", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_MERCHANT", "unitClass": "UNIT_GREAT_MERCHANT", "name": "Great Merchant", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_PROPHET", "unitClass": "UNIT_GREAT_PROPHET", "name": "Great Prophet", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_GENERAL", "unitClass": "UNIT_GREAT_GENERAL", "name": "Great General", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_WRITER", "unitClass": "UNIT_GREAT_WRITER", "name": "Great Writer", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_ARTIST", "unitClass": "UNIT_GREAT_ARTIST", "name": "Great Artist", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},
        {"id": "UNIT_GREAT_MUSICIAN", "unitClass": "UNIT_GREAT_MUSICIAN", "name": "Great Musician", "domain": "Land", "combatClass": "Civilian", "costQuick": 9999, "combatStrength": 0, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_FUTURE_TECH"},

        # Ancient & Classical Core Units
        {"id": "UNIT_WARRIOR", "unitClass": "UNIT_WARRIOR", "name": "Warrior", "domain": "Land", "combatClass": "Melee", "costQuick": 26, "combatStrength": 8, "maxMoves": 2, "sightRange": 2},
        {"id": "UNIT_SCOUT", "unitClass": "UNIT_SCOUT", "name": "Scout", "domain": "Land", "combatClass": "Recon", "costQuick": 16, "combatStrength": 5, "maxMoves": 2, "sightRange": 2, "ignoresTerrainCost": True},
        {"id": "UNIT_ARCHER", "unitClass": "UNIT_ARCHER", "name": "Archer", "domain": "Land", "combatClass": "Archery", "costQuick": 26, "combatStrength": 5, "rangedStrength": 7, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ARCHERY"},
        {"id": "UNIT_SPEARMAN", "unitClass": "UNIT_SPEARMAN", "name": "Spearman", "domain": "Land", "combatClass": "Melee", "costQuick": 37, "combatStrength": 11, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "UNIT_CHARIOT_ARCHER", "unitClass": "UNIT_CHARIOT_ARCHER", "name": "Chariot Archer", "domain": "Land", "combatClass": "MountedRanged", "costQuick": 37, "combatStrength": 6, "rangedStrength": 10, "range": 2, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_THE_WHEEL", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_HORSEMAN", "unitClass": "UNIT_HORSEMAN", "name": "Horseman", "domain": "Land", "combatClass": "Mounted", "costQuick": 50, "combatStrength": 12, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "vsCityBonusPercent": -33, "prereqTech": "TECH_HORSEBACK_RIDING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CATAPULT", "unitClass": "UNIT_CATAPULT", "name": "Catapult", "domain": "Land", "combatClass": "Siege", "costQuick": 50, "combatStrength": 7, "rangedStrength": 8, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "noCitySetupRequired": False, "vsCityBonusPercent": 200, "prereqTech": "TECH_MATHEMATICS"},
        {"id": "UNIT_COMPOSITE_BOWMAN", "unitClass": "UNIT_COMPOSITE_BOWMAN", "name": "Composite Bowman", "domain": "Land", "combatClass": "Archery", "costQuick": 50, "combatStrength": 7, "rangedStrength": 11, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_CONSTRUCTION"},
        {"id": "UNIT_SWORDSMAN", "unitClass": "UNIT_SWORDSMAN", "name": "Swordsman", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 14, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_IRON_WORKING", "requiredResource": "RES_IRON"},
        {"id": "UNIT_TRIREME", "unitClass": "UNIT_TRIREME", "name": "Trireme", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 30, "combatStrength": 10, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_SAILING"},

        # Medieval Era Core Units
        {"id": "UNIT_PIKEMAN", "unitClass": "UNIT_PIKEMAN", "name": "Pikeman", "domain": "Land", "combatClass": "Melee", "costQuick": 60, "combatStrength": 16, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_CIVIL_SERVICE"},
        {"id": "UNIT_KNIGHT", "unitClass": "UNIT_KNIGHT", "name": "Knight", "domain": "Land", "combatClass": "Mounted", "costQuick": 80, "combatStrength": 20, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "vsCityBonusPercent": -33, "prereqTech": "TECH_CHIVALRY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CROSSBOWMAN", "unitClass": "UNIT_CROSSBOWMAN", "name": "Crossbowman", "domain": "Land", "combatClass": "Archery", "costQuick": 80, "combatStrength": 13, "rangedStrength": 18, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_MACHINERY"},
        {"id": "UNIT_TREBUCHET", "unitClass": "UNIT_TREBUCHET", "name": "Trebuchet", "domain": "Land", "combatClass": "Siege", "costQuick": 80, "combatStrength": 12, "rangedStrength": 14, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_PHYSICS"},
        {"id": "UNIT_LONGSWORDSMAN", "unitClass": "UNIT_LONGSWORDSMAN", "name": "Longswordsman", "domain": "Land", "combatClass": "Melee", "costQuick": 80, "combatStrength": 21, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_STEEL", "requiredResource": "RES_IRON"},
        {"id": "UNIT_GALLEASS", "unitClass": "UNIT_GALLEASS", "name": "Galleass", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 67, "combatStrength": 16, "rangedStrength": 17, "range": 2, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_COMPASS"},

        # Renaissance Era Core Units
        {"id": "UNIT_CARAVEL", "unitClass": "UNIT_CARAVEL", "name": "Caravel", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 80, "combatStrength": 20, "maxMoves": 4, "sightRange": 3, "moveAfterAttack": True, "prereqTech": "TECH_ASTRONOMY"},
        {"id": "UNIT_MUSKETMAN", "unitClass": "UNIT_MUSKETMAN", "name": "Musketman", "domain": "Land", "combatClass": "Melee", "costQuick": 100, "combatStrength": 24, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_GUNPOWDER"},
        {"id": "UNIT_FRIGATE", "unitClass": "UNIT_FRIGATE", "name": "Frigate", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 124, "combatStrength": 25, "rangedStrength": 28, "range": 2, "maxMoves": 5, "sightRange": 2, "prereqTech": "TECH_NAVIGATION", "requiredResource": "RES_IRON"},
        {"id": "UNIT_PRIVATEER", "unitClass": "UNIT_PRIVATEER", "name": "Privateer", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 100, "combatStrength": 25, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_NAVIGATION"},
        {"id": "UNIT_LANCER", "unitClass": "UNIT_LANCER", "name": "Lancer", "domain": "Land", "combatClass": "Mounted", "costQuick": 124, "combatStrength": 25, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "vsMountedBonusPercent": 33, "prereqTech": "TECH_METALLURGY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CANNON", "unitClass": "UNIT_CANNON", "name": "Cannon", "domain": "Land", "combatClass": "Siege", "costQuick": 124, "combatStrength": 14, "rangedStrength": 20, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_CHEMISTRY"},

        # Industrial Era Core Units
        {"id": "UNIT_GATLING_GUN", "unitClass": "UNIT_GATLING_GUN", "name": "Gatling Gun", "domain": "Land", "combatClass": "Archery", "costQuick": 150, "combatStrength": 30, "rangedStrength": 30, "range": 1, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_INDUSTRIALIZATION"},
        {"id": "UNIT_RIFLEMAN", "unitClass": "UNIT_RIFLEMAN", "name": "Rifleman", "domain": "Land", "combatClass": "Melee", "costQuick": 150, "combatStrength": 34, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_RIFLING"},
        {"id": "UNIT_CAVALRY", "unitClass": "UNIT_CAVALRY", "name": "Cavalry", "domain": "Land", "combatClass": "Mounted", "costQuick": 150, "combatStrength": 34, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_MILITARY_SCIENCE" if False else "TECH_RIFLING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_IRONCLAD", "unitClass": "UNIT_IRONCLAD", "name": "Ironclad", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 167, "combatStrength": 45, "maxMoves": 3, "sightRange": 2, "vsCityBonusPercent": 33, "prereqTech": "TECH_STEAM_POWER", "requiredResource": "RES_COAL"},
        {"id": "UNIT_ARTILLERY", "unitClass": "UNIT_ARTILLERY", "name": "Artillery", "domain": "Land", "combatClass": "Siege", "costQuick": 167, "combatStrength": 21, "rangedStrength": 28, "range": 3, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "vsCityBonusPercent": 200, "prereqTech": "TECH_DYNAMITE"},

        # Modern Era Core Units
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

        # Atomic & Information Era Core Units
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

        # Civilization Unique Units (Authentic BNW + Lekmod stats!)
        {"id": "UNIT_BOWMAN", "unitClass": "UNIT_ARCHER", "name": "Bowman", "civ": "CIV_BABYLON", "domain": "Land", "combatClass": "Archery", "costQuick": 26, "combatStrength": 7, "rangedStrength": 9, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ARCHERY"},
        {"id": "UNIT_HOPLITE", "unitClass": "UNIT_SPEARMAN", "name": "Hoplite", "civ": "CIV_GREECE", "domain": "Land", "combatClass": "Melee", "costQuick": 37, "combatStrength": 13, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "UNIT_IMMORTAL", "unitClass": "UNIT_SPEARMAN", "name": "Immortal", "civ": "CIV_PERSIA", "domain": "Land", "combatClass": "Melee", "costQuick": 37, "combatStrength": 12, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "fortifyHealBonus": 10, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "UNIT_WAR_CHARIOT", "unitClass": "UNIT_CHARIOT_ARCHER", "name": "War Chariot", "civ": "CIV_EGYPT", "domain": "Land", "combatClass": "MountedRanged", "costQuick": 37, "combatStrength": 6, "rangedStrength": 10, "range": 2, "maxMoves": 5, "sightRange": 2, "prereqTech": "TECH_THE_WHEEL"},
        {"id": "UNIT_AFRICAN_ELEPHANT", "unitClass": "UNIT_HORSEMAN", "name": "African Forest Elephant", "civ": "CIV_CARTHAGE", "domain": "Land", "combatClass": "Mounted", "costQuick": 50, "combatStrength": 14, "maxMoves": 3, "sightRange": 2, "moveAfterAttack": True, "fearedAura": True, "prereqTech": "TECH_HORSEBACK_RIDING"},
        {"id": "UNIT_BALLISTA", "unitClass": "UNIT_CATAPULT", "name": "Ballista", "civ": "CIV_ROME", "domain": "Land", "combatClass": "Siege", "costQuick": 50, "combatStrength": 8, "rangedStrength": 10, "range": 2, "maxMoves": 2, "sightRange": 2, "indirectFire": True, "noCitySetupRequired": True, "vsCityBonusPercent": 100, "prereqTech": "TECH_MATHEMATICS"},
        {"id": "UNIT_LEGION", "unitClass": "UNIT_SWORDSMAN", "name": "Legion", "civ": "CIV_ROME", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 17, "maxMoves": 2, "sightRange": 2, "canBuildRoads": True, "prereqTech": "TECH_IRON_WORKING", "requiredResource": "RES_IRON"},
        {"id": "UNIT_JAGUAR", "unitClass": "UNIT_WARRIOR", "name": "Jaguar", "civ": "CIV_AZTEC", "domain": "Land", "combatClass": "Melee", "costQuick": 26, "combatStrength": 8, "maxMoves": 2, "sightRange": 2, "ignoresTerrainCost": True, "fortifyHealBonus": 15},
        {"id": "UNIT_PATHFINDER", "unitClass": "UNIT_SCOUT", "name": "Pathfinder", "civ": "CIV_SHOSHONE", "domain": "Land", "combatClass": "Recon", "costQuick": 24, "combatStrength": 8, "maxMoves": 2, "sightRange": 2, "ignoresTerrainCost": True},
        {"id": "UNIT_MAORI_WARRIOR", "unitClass": "UNIT_WARRIOR", "name": "Maori Warrior", "civ": "CIV_POLYNESIA", "domain": "Land", "combatClass": "Melee", "costQuick": 26, "combatStrength": 8, "maxMoves": 2, "sightRange": 2, "fearedAura": True},
        {"id": "UNIT_ATLATLIST", "unitClass": "UNIT_ARCHER", "name": "Atlatlist", "civ": "CIV_MAYA", "domain": "Land", "combatClass": "Archery", "costQuick": 24, "combatStrength": 5, "rangedStrength": 7, "range": 2, "maxMoves": 2, "sightRange": 2},
        {"id": "UNIT_SLINGER", "unitClass": "UNIT_ARCHER", "name": "Slinger", "civ": "CIV_INCA", "domain": "Land", "combatClass": "Archery", "costQuick": 26, "combatStrength": 4, "rangedStrength": 7, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_ARCHERY"},
        {"id": "UNIT_PICTISH_WARRIOR", "unitClass": "UNIT_SPEARMAN", "name": "Pictish Warrior", "civ": "CIV_CELTS", "domain": "Land", "combatClass": "Melee", "costQuick": 37, "combatStrength": 11, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "UNIT_BATTERING_RAM", "unitClass": "UNIT_SPEARMAN", "name": "Battering Ram", "civ": "CIV_HUNS", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 10, "maxMoves": 2, "sightRange": 2, "vsCityBonusPercent": 300, "prereqTech": "TECH_BRONZE_WORKING"},
        {"id": "UNIT_HORSE_ARCHER", "unitClass": "UNIT_CHARIOT_ARCHER", "name": "Horse Archer", "civ": "CIV_HUNS", "domain": "Land", "combatClass": "MountedRanged", "costQuick": 37, "combatStrength": 7, "rangedStrength": 10, "range": 2, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_THE_WHEEL"},
        {"id": "UNIT_SIEGE_TOWER", "unitClass": "UNIT_CATAPULT", "name": "Siege Tower", "civ": "CIV_ASSYRIA", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 12, "maxMoves": 2, "sightRange": 2, "vsCityBonusPercent": 200, "prereqTech": "TECH_MATHEMATICS"},
        {"id": "UNIT_CATAPHRACT", "unitClass": "UNIT_HORSEMAN", "name": "Cataphract", "civ": "CIV_BYZANTIUM", "domain": "Land", "combatClass": "Mounted", "costQuick": 50, "combatStrength": 15, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_HORSEBACK_RIDING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_COMPANION_CAVALRY", "unitClass": "UNIT_HORSEMAN", "name": "Companion Cavalry", "civ": "CIV_GREECE", "domain": "Land", "combatClass": "Mounted", "costQuick": 50, "combatStrength": 14, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_HORSEBACK_RIDING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_DROMON", "unitClass": "UNIT_TRIREME", "name": "Dromon", "civ": "CIV_BYZANTIUM", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 37, "combatStrength": 8, "rangedStrength": 10, "range": 2, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_SAILING"},
        {"id": "UNIT_MOHAWK_WARRIOR", "unitClass": "UNIT_SWORDSMAN", "name": "Mohawk Warrior", "civ": "CIV_IROQUOIS", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 14, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_IRON_WORKING"},
        {"id": "UNIT_KRIS_SWORDSMAN", "unitClass": "UNIT_SWORDSMAN", "name": "Kris Swordsman", "civ": "CIV_INDONESIA", "domain": "Land", "combatClass": "Melee", "costQuick": 50, "combatStrength": 14, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_IRON_WORKING", "requiredResource": "RES_IRON"},
        {"id": "UNIT_IMPI", "unitClass": "UNIT_PIKEMAN", "name": "Impi", "civ": "CIV_ZULU", "domain": "Land", "combatClass": "Melee", "costQuick": 60, "combatStrength": 16, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_CIVIL_SERVICE"},
        {"id": "UNIT_CHUKONU", "unitClass": "UNIT_CROSSBOWMAN", "name": "Chu-Ko-Nu", "civ": "CIV_CHINA", "domain": "Land", "combatClass": "Archery", "costQuick": 80, "combatStrength": 13, "rangedStrength": 14, "range": 2, "maxMoves": 2, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_MACHINERY"},
        {"id": "UNIT_LONGBOWMAN", "unitClass": "UNIT_CROSSBOWMAN", "name": "Longbowman", "civ": "CIV_ENGLAND", "domain": "Land", "combatClass": "Archery", "costQuick": 80, "combatStrength": 13, "rangedStrength": 18, "range": 3, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_MACHINERY"},
        {"id": "UNIT_CAMEL_ARCHER", "unitClass": "UNIT_KNIGHT", "name": "Camel Archer", "civ": "CIV_ARABIA", "domain": "Land", "combatClass": "MountedRanged", "costQuick": 80, "combatStrength": 17, "rangedStrength": 21, "range": 2, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_CHIVALRY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_KESHIK", "unitClass": "UNIT_KNIGHT", "name": "Keshik", "civ": "CIV_MONGOLIA", "domain": "Land", "combatClass": "MountedRanged", "costQuick": 80, "combatStrength": 15, "rangedStrength": 16, "range": 2, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_CHIVALRY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_NARESUAN_ELEPHANT", "unitClass": "UNIT_KNIGHT", "name": "Naresuan's Elephant", "civ": "CIV_SIAM", "domain": "Land", "combatClass": "Mounted", "costQuick": 80, "combatStrength": 25, "maxMoves": 3, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_CHIVALRY"},
        {"id": "UNIT_MANDEKALU_CAVALRY", "unitClass": "UNIT_KNIGHT", "name": "Mandekalu Cavalry", "civ": "CIV_SONGHAI", "domain": "Land", "combatClass": "Mounted", "costQuick": 74, "combatStrength": 20, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_CHIVALRY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_SAMURAI", "unitClass": "UNIT_LONGSWORDSMAN", "name": "Samurai", "civ": "CIV_JAPAN", "domain": "Land", "combatClass": "Melee", "costQuick": 80, "combatStrength": 21, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_STEEL", "requiredResource": "RES_IRON"},
        {"id": "UNIT_BERSERKER", "unitClass": "UNIT_LONGSWORDSMAN", "name": "Berserker", "civ": "CIV_DENMARK", "domain": "Land", "combatClass": "Melee", "costQuick": 80, "combatStrength": 21, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_METAL_CASTING", "requiredResource": "RES_IRON"},
        {"id": "UNIT_HWACHA", "unitClass": "UNIT_TREBUCHET", "name": "Hwacha", "civ": "CIV_KOREA", "domain": "Land", "combatClass": "Siege", "costQuick": 80, "combatStrength": 11, "rangedStrength": 26, "range": 2, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_PHYSICS"},
        {"id": "UNIT_GREAT_GALLEASS", "unitClass": "UNIT_GALLEASS", "name": "Great Galleass", "civ": "CIV_VENICE", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 74, "combatStrength": 18, "rangedStrength": 20, "range": 2, "maxMoves": 3, "sightRange": 2, "prereqTech": "TECH_COMPASS"},
        {"id": "UNIT_JANISSARY", "unitClass": "UNIT_MUSKETMAN", "name": "Janissary", "civ": "CIV_OTTOMANS", "domain": "Land", "combatClass": "Melee", "costQuick": 100, "combatStrength": 24, "maxMoves": 2, "sightRange": 2, "fortifyHealBonus": 25, "prereqTech": "TECH_GUNPOWDER"},
        {"id": "UNIT_MUSKETEER", "unitClass": "UNIT_MUSKETMAN", "name": "Musketeer", "civ": "CIV_FRANCE", "domain": "Land", "combatClass": "Melee", "costQuick": 100, "combatStrength": 28, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_GUNPOWDER"},
        {"id": "UNIT_MINUTEMAN", "unitClass": "UNIT_MUSKETMAN", "name": "Minuteman", "civ": "CIV_AMERICA", "domain": "Land", "combatClass": "Melee", "costQuick": 100, "combatStrength": 24, "maxMoves": 2, "sightRange": 2, "ignoresTerrainCost": True, "prereqTech": "TECH_GUNPOWDER"},
        {"id": "UNIT_TERCIO", "unitClass": "UNIT_MUSKETMAN", "name": "Tercio", "civ": "CIV_SPAIN", "domain": "Land", "combatClass": "Melee", "costQuick": 107, "combatStrength": 26, "maxMoves": 2, "sightRange": 2, "vsMountedBonusPercent": 50, "prereqTech": "TECH_GUNPOWDER"},
        {"id": "UNIT_WINGED_HUSSAR", "unitClass": "UNIT_LANCER", "name": "Winged Hussar", "civ": "CIV_POLAND", "domain": "Land", "combatClass": "Mounted", "costQuick": 124, "combatStrength": 28, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_METALLURGY", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_SHIP_OF_THE_LINE", "unitClass": "UNIT_FRIGATE", "name": "Ship of the Line", "civ": "CIV_ENGLAND", "domain": "Sea", "combatClass": "NavalRanged", "costQuick": 114, "combatStrength": 30, "rangedStrength": 35, "range": 2, "maxMoves": 5, "sightRange": 3, "prereqTech": "TECH_NAVIGATION", "requiredResource": "RES_IRON"},
        {"id": "UNIT_SEA_BEGGAR", "unitClass": "UNIT_PRIVATEER", "name": "Sea Beggar", "civ": "CIV_NETHERLANDS", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 100, "combatStrength": 25, "maxMoves": 5, "sightRange": 2, "vsCityBonusPercent": 50, "prereqTech": "TECH_NAVIGATION"},
        {"id": "UNIT_NAU", "unitClass": "UNIT_CARAVEL", "name": "Nau", "civ": "CIV_PORTUGAL", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 80, "combatStrength": 20, "maxMoves": 5, "sightRange": 3, "prereqTech": "TECH_ASTRONOMY"},
        {"id": "UNIT_TURTLE_SHIP", "unitClass": "UNIT_CARAVEL", "name": "Turtle Ship", "civ": "CIV_KOREA", "domain": "Sea", "combatClass": "NavalMelee", "costQuick": 80, "combatStrength": 36, "maxMoves": 4, "sightRange": 2, "prereqTech": "TECH_ASTRONOMY"},
        {"id": "UNIT_COSSACK", "unitClass": "UNIT_CAVALRY", "name": "Cossack", "civ": "CIV_RUSSIA", "domain": "Land", "combatClass": "Mounted", "costQuick": 150, "combatStrength": 34, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_RIFLING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_HUSSAR", "unitClass": "UNIT_CAVALRY", "name": "Hussar", "civ": "CIV_AUSTRIA", "domain": "Land", "combatClass": "Mounted", "costQuick": 150, "combatStrength": 34, "maxMoves": 5, "sightRange": 3, "moveAfterAttack": True, "prereqTech": "TECH_RIFLING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_BERBER_CAVALRY", "unitClass": "UNIT_CAVALRY", "name": "Berber Cavalry", "civ": "CIV_MOROCCO", "domain": "Land", "combatClass": "Mounted", "costQuick": 150, "combatStrength": 34, "maxMoves": 4, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_RIFLING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_COMANCHE_RIDERS", "unitClass": "UNIT_CAVALRY", "name": "Comanche Riders", "civ": "CIV_SHOSHONE", "domain": "Land", "combatClass": "Mounted", "costQuick": 134, "combatStrength": 34, "maxMoves": 5, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_RIFLING", "requiredResource": "RES_HORSES"},
        {"id": "UNIT_CAROLEAN", "unitClass": "UNIT_RIFLEMAN", "name": "Carolean", "civ": "CIV_SWEDEN", "domain": "Land", "combatClass": "Melee", "costQuick": 150, "combatStrength": 34, "maxMoves": 2, "sightRange": 2, "fortifyHealBonus": 15, "prereqTech": "TECH_RIFLING"},
        {"id": "UNIT_MEHAL_SEFARI", "unitClass": "UNIT_RIFLEMAN", "name": "Mehal Sefari", "civ": "CIV_ETHIOPIA", "domain": "Land", "combatClass": "Melee", "costQuick": 134, "combatStrength": 34, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_RIFLING"},
        {"id": "UNIT_PRACINHA", "unitClass": "UNIT_INFANTRY", "name": "Pracinha", "civ": "CIV_BRAZIL", "domain": "Land", "combatClass": "Melee", "costQuick": 250, "combatStrength": 70, "maxMoves": 2, "sightRange": 2, "prereqTech": "TECH_PLASTICS"},
        {"id": "UNIT_PANZER", "unitClass": "UNIT_TANK", "name": "Panzer", "civ": "CIV_GERMANY", "domain": "Land", "combatClass": "Armor", "costQuick": 250, "combatStrength": 80, "maxMoves": 6, "sightRange": 2, "moveAfterAttack": True, "prereqTech": "TECH_COMBINED_ARMS", "requiredResource": "RES_OIL"},
        {"id": "UNIT_B17", "unitClass": "UNIT_BOMBER", "name": "B17", "civ": "CIV_AMERICA", "domain": "Air", "combatClass": "Air", "costQuick": 250, "combatStrength": 70, "rangedStrength": 70, "range": 10, "maxMoves": 2, "sightRange": 2, "vsCityBonusPercent": 33, "prereqTech": "TECH_RADAR", "requiredResource": "RES_OIL"},
    ]
    return {"units": units}


def build_buildings():
    # Complete 8-Era Buildings, Specialist Buildings, Religious Buildings, Unique Buildings, National Wonders & World Wonders!
    buildings = [
        # Ancient & Classical Core Buildings
        {"id": "BLDG_PALACE", "buildingClass": "BLDG_PALACE", "name": "Palace", "costQuick": 0, "goldMaintenance": 0, "yields": {"production": 3, "gold": 3, "science": 3, "culture": 1}, "cityDefenseBonus": 2},
        {"id": "BLDG_MONUMENT", "buildingClass": "BLDG_MONUMENT", "name": "Monument", "costQuick": 26, "goldMaintenance": 1, "yields": {"culture": 2}},
        {"id": "BLDG_SHRINE", "buildingClass": "BLDG_SHRINE", "name": "Shrine", "costQuick": 20, "goldMaintenance": 1, "prereqTech": "TECH_POTTERY", "yields": {"faith": 1}},
        {"id": "BLDG_GRANARY", "buildingClass": "BLDG_GRANARY", "name": "Granary", "costQuick": 40, "goldMaintenance": 1, "prereqTech": "TECH_POTTERY", "yields": {"food": 2}},
        {"id": "BLDG_LIBRARY", "buildingClass": "BLDG_LIBRARY", "name": "Library", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_WRITING", "sciencePerTwoPop": 1},
        {"id": "BLDG_WATER_MILL", "buildingClass": "BLDG_WATER_MILL", "name": "Water Mill", "costQuick": 50, "goldMaintenance": 2, "prereqTech": "TECH_THE_WHEEL", "yields": {"food": 2, "production": 1}},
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

        # Medieval Era Buildings
        {"id": "BLDG_GARDEN", "buildingClass": "BLDG_GARDEN", "name": "Garden", "costQuick": 80, "goldMaintenance": 1, "prereqTech": "TECH_THEOLOGY", "greatPersonRatePct": 25},
        {"id": "BLDG_FORGE", "buildingClass": "BLDG_FORGE", "name": "Forge", "costQuick": 80, "goldMaintenance": 1, "prereqTech": "TECH_METAL_CASTING", "yields": {"production": 2}},
        {"id": "BLDG_WORKSHOP", "buildingClass": "BLDG_WORKSHOP", "name": "Workshop", "costQuick": 80, "goldMaintenance": 2, "prereqTech": "TECH_METAL_CASTING", "yields": {"production": 2}, "prodPct": 10, "specialistType": "Engineer", "specialistSlots": 1},
        {"id": "BLDG_HARBOR", "buildingClass": "BLDG_HARBOR", "name": "Harbor", "costQuick": 80, "goldMaintenance": 2, "prereqTech": "TECH_COMPASS", "requiresCoast": True, "yields": {"gold": 2}},
        {"id": "BLDG_UNIVERSITY", "buildingClass": "BLDG_UNIVERSITY", "name": "University", "costQuick": 107, "goldMaintenance": 2, "prereqTech": "TECH_EDUCATION", "sciencePct": 33, "specialistType": "Scientist", "specialistSlots": 2},
        {"id": "BLDG_CASTLE", "buildingClass": "BLDG_CASTLE", "name": "Castle", "costQuick": 107, "goldMaintenance": 0, "prereqTech": "TECH_CHIVALRY", "cityDefenseBonus": 7, "cityHPBonus": 25},
        {"id": "BLDG_ARMORY", "buildingClass": "BLDG_ARMORY", "name": "Armory", "costQuick": 107, "goldMaintenance": 1, "prereqTech": "TECH_STEEL"},

        # Renaissance Era Buildings
        {"id": "BLDG_OBSERVATORY", "buildingClass": "BLDG_OBSERVATORY", "name": "Observatory", "costQuick": 134, "goldMaintenance": 0, "prereqTech": "TECH_ASTRONOMY", "sciencePct": 50},
        {"id": "BLDG_OPERA_HOUSE", "buildingClass": "BLDG_OPERA_HOUSE", "name": "Opera House", "costQuick": 134, "goldMaintenance": 1, "prereqTech": "TECH_ACOUSTICS", "yields": {"culture": 2}, "specialistType": "Artist", "specialistSlots": 1},
        {"id": "BLDG_BANK", "buildingClass": "BLDG_BANK", "name": "Bank", "costQuick": 134, "goldMaintenance": 0, "prereqTech": "TECH_BANKING", "yields": {"gold": 2}, "goldPct": 25, "specialistType": "Merchant", "specialistSlots": 1},
        {"id": "BLDG_ZOO", "buildingClass": "BLDG_ZOO", "name": "Zoo", "costQuick": 134, "goldMaintenance": 2, "prereqTech": "TECH_PRINTING_PRESS", "yields": {"happiness": 2}},
        {"id": "BLDG_SEAPORT", "buildingClass": "BLDG_SEAPORT", "name": "Seaport", "costQuick": 167, "goldMaintenance": 2, "prereqTech": "TECH_NAVIGATION", "requiresCoast": True, "yields": {"production": 2, "gold": 2}},
        {"id": "BLDG_WINDMILL", "buildingClass": "BLDG_WINDMILL", "name": "Windmill", "costQuick": 167, "goldMaintenance": 2, "prereqTech": "TECH_ECONOMICS", "yields": {"production": 2}, "prodPct": 10, "specialistType": "Engineer", "specialistSlots": 1},

        # Industrial Era Buildings
        {"id": "BLDG_MUSEUM", "buildingClass": "BLDG_MUSEUM", "name": "Museum", "costQuick": 200, "goldMaintenance": 1, "prereqTech": "TECH_ARCHAEOLOGY", "yields": {"culture": 3}, "specialistType": "Artist", "specialistSlots": 2},
        {"id": "BLDG_PUBLIC_SCHOOL", "buildingClass": "BLDG_PUBLIC_SCHOOL", "name": "Public School", "costQuick": 200, "goldMaintenance": 3, "prereqTech": "TECH_SCIENTIFIC_THEORY", "yields": {"science": 3}, "sciencePerTwoPop": 1, "specialistType": "Scientist", "specialistSlots": 1},
        {"id": "BLDG_FACTORY", "buildingClass": "BLDG_FACTORY", "name": "Factory", "costQuick": 240, "goldMaintenance": 3, "prereqTech": "TECH_INDUSTRIALIZATION", "yields": {"production": 4}, "prodPct": 10, "specialistType": "Engineer", "specialistSlots": 2},
        {"id": "BLDG_MILITARY_ACADEMY", "buildingClass": "BLDG_MILITARY_ACADEMY", "name": "Military Academy", "costQuick": 200, "goldMaintenance": 1, "prereqTech": "TECH_RIFLING"},
        {"id": "BLDG_HOSPITAL", "buildingClass": "BLDG_HOSPITAL", "name": "Hospital", "costQuick": 240, "goldMaintenance": 2, "prereqTech": "TECH_BIOLOGY", "yields": {"food": 5}},
        {"id": "BLDG_STOCK_EXCHANGE", "buildingClass": "BLDG_STOCK_EXCHANGE", "name": "Stock Exchange", "costQuick": 240, "goldMaintenance": 0, "prereqTech": "TECH_ELECTRICITY", "yields": {"gold": 3}, "goldPct": 33, "specialistType": "Merchant", "specialistSlots": 2},
        {"id": "BLDG_HYDRO_PLANT", "buildingClass": "BLDG_HYDRO_PLANT", "name": "Hydro Plant", "costQuick": 240, "goldMaintenance": 3, "prereqTech": "TECH_ELECTRICITY", "yields": {"production": 5}},

        # Modern, Atomic & Information Era Buildings
        {"id": "BLDG_BROADCAST_TOWER", "buildingClass": "BLDG_BROADCAST_TOWER", "name": "Broadcast Tower", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_RADIO", "yields": {"culture": 3}, "culturePct": 33, "specialistType": "Musician", "specialistSlots": 1},
        {"id": "BLDG_RESEARCH_LAB", "buildingClass": "BLDG_RESEARCH_LAB", "name": "Research Lab", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_PLASTICS", "yields": {"science": 4}, "sciencePct": 50, "specialistType": "Scientist", "specialistSlots": 1},
        {"id": "BLDG_STADIUM", "buildingClass": "BLDG_STADIUM", "name": "Stadium", "costQuick": 334, "goldMaintenance": 2, "prereqTech": "TECH_REFRIGERATION", "yields": {"happiness": 2}},
        {"id": "BLDG_MEDICAL_LAB", "buildingClass": "BLDG_MEDICAL_LAB", "name": "Medical Lab", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_PENICILLIN", "foodCarryoverPct": 25},
        {"id": "BLDG_NUCLEAR_PLANT", "buildingClass": "BLDG_NUCLEAR_PLANT", "name": "Nuclear Plant", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_NUCLEAR_FISSION", "yields": {"production": 5}, "prodPct": 15},
        {"id": "BLDG_SOLAR_PLANT", "buildingClass": "BLDG_SOLAR_PLANT", "name": "Solar Plant", "costQuick": 334, "goldMaintenance": 3, "prereqTech": "TECH_ECOLOGY", "yields": {"production": 5}, "prodPct": 15},
        {"id": "BLDG_SPACESHIP_FACTORY", "buildingClass": "BLDG_SPACESHIP_FACTORY", "name": "Spaceship Factory", "costQuick": 240, "goldMaintenance": 3, "prereqTech": "TECH_ROBOTICS", "yields": {"production": 4}, "prodPct": 15},

        # Faith-Purchasable Religious Follower Buildings
        {"id": "BLDG_PAGODA", "buildingClass": "BLDG_PAGODA", "name": "Pagoda", "costQuick": 134, "goldMaintenance": 0, "faithPurchasable": True, "yields": {"faith": 2, "culture": 2, "happiness": 2}},
        {"id": "BLDG_MOSQUE", "buildingClass": "BLDG_MOSQUE", "name": "Mosque", "costQuick": 134, "goldMaintenance": 0, "faithPurchasable": True, "yields": {"faith": 3, "culture": 2, "happiness": 1}},
        {"id": "BLDG_CATHEDRAL", "buildingClass": "BLDG_CATHEDRAL", "name": "Cathedral", "costQuick": 134, "goldMaintenance": 0, "faithPurchasable": True, "yields": {"faith": 1, "culture": 2, "happiness": 1}},

        # National Wonders
        {"id": "BLDG_NATIONAL_COLLEGE", "buildingClass": "BLDG_NATIONAL_COLLEGE", "name": "National College", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_PHILOSOPHY", "yields": {"science": 3, "culture": 1}, "sciencePct": 50},
        {"id": "BLDG_NATIONAL_EPIC", "buildingClass": "BLDG_NATIONAL_EPIC", "name": "National Epic", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_DRAMA_POETRY", "yields": {"culture": 1}, "greatPersonRatePct": 25},
        {"id": "BLDG_HEROIC_EPIC", "buildingClass": "BLDG_HEROIC_EPIC", "name": "Heroic Epic", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_IRON_WORKING", "yields": {"culture": 1}},
        {"id": "BLDG_IRONWORKS", "buildingClass": "BLDG_IRONWORKS", "name": "Ironworks", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_MACHINERY", "yields": {"production": 8, "culture": 1}},
        {"id": "BLDG_CIRCUS_MAXIMUS", "buildingClass": "BLDG_CIRCUS_MAXIMUS", "name": "Circus Maximus", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_HORSEBACK_RIDING", "yields": {"happiness": 5, "culture": 1}},
        {"id": "BLDG_OXFORD_UNIVERSITY", "buildingClass": "BLDG_OXFORD_UNIVERSITY", "name": "Oxford University", "costQuick": 84, "goldMaintenance": 0, "prereqTech": "TECH_EDUCATION", "yields": {"science": 3, "culture": 1}},

        # Civilization Unique Buildings
        {"id": "BLDG_WALLS_OF_BABYLON", "buildingClass": "BLDG_WALLS", "name": "Walls of Babylon", "civ": "CIV_BABYLON", "costQuick": 44, "goldMaintenance": 0, "prereqTech": "TECH_MASONRY", "cityDefenseBonus": 6, "cityHPBonus": 100},
        {"id": "BLDG_COTHON", "buildingClass": "BLDG_LIGHTHOUSE", "name": "Cothon", "civ": "CIV_CARTHAGE", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_OPTICS", "requiresCoast": True, "yields": {"food": 2, "production": 1}},
        {"id": "BLDG_ODEON", "buildingClass": "BLDG_AMPHITHEATER", "name": "Odeon", "civ": "CIV_GREECE", "costQuick": 67, "goldMaintenance": 0, "prereqTech": "TECH_WRITING", "yields": {"culture": 4, "gold": 1}, "specialistType": "Writer", "specialistSlots": 1},
        {"id": "BLDG_BURIAL_TOMB", "buildingClass": "BLDG_TEMPLE", "name": "Burial Tomb", "civ": "CIV_EGYPT", "costQuick": 50, "goldMaintenance": 0, "prereqTech": "TECH_PHILOSOPHY", "yields": {"faith": 2, "happiness": 2}},
        {"id": "BLDG_STELE", "buildingClass": "BLDG_MONUMENT", "name": "Stele", "civ": "CIV_ETHIOPIA", "costQuick": 26, "goldMaintenance": 1, "yields": {"culture": 2, "faith": 2}},
        {"id": "BLDG_PYRAMID", "buildingClass": "BLDG_SHRINE", "name": "Pyramid", "civ": "CIV_MAYA", "costQuick": 26, "goldMaintenance": 1, "prereqTech": "TECH_POTTERY", "yields": {"faith": 2, "science": 2}},
        {"id": "BLDG_PAPER_MAKER", "buildingClass": "BLDG_LIBRARY", "name": "Paper Maker", "civ": "CIV_CHINA", "costQuick": 50, "goldMaintenance": 0, "prereqTech": "TECH_WRITING", "sciencePerTwoPop": 1, "yields": {"gold": 2}},
        {"id": "BLDG_ROYAL_LIBRARY", "buildingClass": "BLDG_LIBRARY", "name": "Royal Library", "civ": "CIV_ASSYRIA", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_WRITING", "sciencePerTwoPop": 1, "yields": {"culture": 1}},
        {"id": "BLDG_FLOATING_GARDENS", "buildingClass": "BLDG_WATER_MILL", "name": "Floating Gardens", "civ": "CIV_AZTEC", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_THE_WHEEL", "yields": {"food": 3, "production": 1}},
        {"id": "BLDG_IKANDA", "buildingClass": "BLDG_BARRACKS", "name": "Ikanda", "civ": "CIV_ZULU", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_BRONZE_WORKING", "yields": {"production": 1}},
        {"id": "BLDG_KREPOST", "buildingClass": "BLDG_BARRACKS", "name": "Krepost", "civ": "CIV_RUSSIA", "costQuick": 50, "goldMaintenance": 1, "prereqTech": "TECH_BRONZE_WORKING", "yields": {"culture": 1}},
        {"id": "BLDG_DUCAL_STABLE", "buildingClass": "BLDG_STABLE", "name": "Ducal Stable", "civ": "CIV_POLAND", "costQuick": 50, "goldMaintenance": 0, "prereqTech": "TECH_HORSEBACK_RIDING", "yields": {"production": 2, "gold": 2}},
        {"id": "BLDG_BAZAAR", "buildingClass": "BLDG_MARKET", "name": "Bazaar", "civ": "CIV_ARABIA", "costQuick": 67, "goldMaintenance": 0, "prereqTech": "TECH_CURRENCY", "yields": {"gold": 3, "happiness": 2}, "goldPct": 25, "specialistType": "Merchant", "specialistSlots": 1},
        {"id": "BLDG_MUD_PYRAMID_MOSQUE", "buildingClass": "BLDG_TEMPLE", "name": "Mud Pyramid Mosque", "civ": "CIV_SONGHAI", "costQuick": 50, "goldMaintenance": 0, "prereqTech": "TECH_PHILOSOPHY", "yields": {"faith": 2, "culture": 2}},
        {"id": "BLDG_CANDI", "buildingClass": "BLDG_GARDEN", "name": "Candi", "civ": "CIV_INDONESIA", "costQuick": 80, "goldMaintenance": 1, "prereqTech": "TECH_THEOLOGY", "yields": {"faith": 4}, "greatPersonRatePct": 25},
        {"id": "BLDG_LONGHOUSE", "buildingClass": "BLDG_WORKSHOP", "name": "Longhouse", "civ": "CIV_IROQUOIS", "costQuick": 67, "goldMaintenance": 2, "prereqTech": "TECH_METAL_CASTING", "yields": {"production": 4}, "specialistType": "Engineer", "specialistSlots": 1},
        {"id": "BLDG_WAT", "buildingClass": "BLDG_UNIVERSITY", "name": "Wat", "civ": "CIV_SIAM", "costQuick": 107, "goldMaintenance": 2, "prereqTech": "TECH_EDUCATION", "yields": {"culture": 3}, "sciencePct": 33, "specialistType": "Scientist", "specialistSlots": 2},
        {"id": "BLDG_MUGHAL_FORT", "buildingClass": "BLDG_CASTLE", "name": "Mughal Fort", "civ": "CIV_INDIA", "costQuick": 100, "goldMaintenance": 0, "prereqTech": "TECH_CHIVALRY", "yields": {"culture": 2}, "cityDefenseBonus": 7, "cityHPBonus": 25},
        {"id": "BLDG_SATRAPS_COURT", "buildingClass": "BLDG_BANK", "name": "Satrap's Court", "civ": "CIV_PERSIA", "costQuick": 134, "goldMaintenance": 0, "prereqTech": "TECH_BANKING", "yields": {"gold": 3, "happiness": 2}, "goldPct": 25, "specialistType": "Merchant", "specialistSlots": 1},
        {"id": "BLDG_HANSE", "buildingClass": "BLDG_BANK", "name": "Hanse", "civ": "CIV_GERMANY", "costQuick": 134, "goldMaintenance": 0, "prereqTech": "TECH_BANKING", "yields": {"gold": 2, "production": 3}, "goldPct": 25, "prodPct": 10, "specialistType": "Merchant", "specialistSlots": 1},
        {"id": "BLDG_CEILIDH_HALL", "buildingClass": "BLDG_OPERA_HOUSE", "name": "Ceilidh Hall", "civ": "CIV_CELTS", "costQuick": 134, "goldMaintenance": 1, "prereqTech": "TECH_ACOUSTICS", "yields": {"culture": 2, "happiness": 3}, "specialistType": "Artist", "specialistSlots": 1},
        {"id": "BLDG_COFFEE_HOUSE", "buildingClass": "BLDG_WINDMILL", "name": "Coffee House", "civ": "CIV_AUSTRIA", "costQuick": 167, "goldMaintenance": 2, "prereqTech": "TECH_ECONOMICS", "yields": {"production": 2}, "prodPct": 10, "greatPersonRatePct": 25, "specialistType": "Engineer", "specialistSlots": 1},

        # World Wonders across All 8 Eras!
        {"id": "WONDER_TEMPLE_OF_ARTEMIS", "buildingClass": "WONDER_TEMPLE_OF_ARTEMIS", "name": "Temple of Artemis", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_ARCHERY", "isWorldWonder": True, "yields": {"food": 2, "culture": 1}},
        {"id": "WONDER_STONEHENGE", "buildingClass": "WONDER_STONEHENGE", "name": "Stonehenge", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_CALENDAR", "isWorldWonder": True, "yields": {"faith": 6, "culture": 1}},
        {"id": "WONDER_GREAT_LIBRARY", "buildingClass": "WONDER_GREAT_LIBRARY", "name": "Great Library", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_WRITING", "isWorldWonder": True, "yields": {"science": 3, "culture": 1}},
        {"id": "WONDER_PYRAMIDS", "buildingClass": "WONDER_PYRAMIDS", "name": "Pyramids", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_MASONRY", "isWorldWonder": True, "yields": {"culture": 1}},
        {"id": "WONDER_GREAT_LIGHTHOUSE", "buildingClass": "WONDER_GREAT_LIGHTHOUSE", "name": "Great Lighthouse", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_OPTICS", "isWorldWonder": True, "requiresCoast": True, "yields": {"culture": 1}},
        {"id": "WONDER_HANGING_GARDENS", "buildingClass": "WONDER_HANGING_GARDENS", "name": "Hanging Gardens", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_MATHEMATICS", "isWorldWonder": True, "yields": {"food": 6, "culture": 1}},
        {"id": "WONDER_ORACLE", "buildingClass": "WONDER_ORACLE", "name": "Oracle", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_PHILOSOPHY", "isWorldWonder": True, "yields": {"culture": 3}},
        {"id": "WONDER_PETRA", "buildingClass": "WONDER_PETRA", "name": "Petra", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_CURRENCY", "isWorldWonder": True, "yields": {"food": 2, "production": 2, "gold": 3, "culture": 1}},
        {"id": "WONDER_COLOSSUS", "buildingClass": "WONDER_COLOSSUS", "name": "Colossus", "costQuick": 123, "goldMaintenance": 0, "prereqTech": "TECH_IRON_WORKING", "isWorldWonder": True, "requiresCoast": True, "yields": {"gold": 5, "culture": 1}},
        {"id": "WONDER_GREAT_WALL", "buildingClass": "WONDER_GREAT_WALL", "name": "Great Wall", "costQuick": 167, "goldMaintenance": 0, "prereqTech": "TECH_ENGINEERING", "isWorldWonder": True, "yields": {"culture": 1}, "cityDefenseBonus": 7, "cityHPBonus": 50},
        {"id": "WONDER_CHICHEN_ITZA", "buildingClass": "WONDER_CHICHEN_ITZA", "name": "Chichen Itza", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_CIVIL_SERVICE", "isWorldWonder": True, "yields": {"happiness": 4, "culture": 1}},
        {"id": "WONDER_HAGIA_SOPHIA", "buildingClass": "WONDER_HAGIA_SOPHIA", "name": "Hagia Sophia", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_THEOLOGY", "isWorldWonder": True, "yields": {"faith": 4, "culture": 1}},
        {"id": "WONDER_MACHU_PICCHU", "buildingClass": "WONDER_MACHU_PICCHU", "name": "Machu Picchu", "costQuick": 200, "goldMaintenance": 0, "prereqTech": "TECH_GUILDS", "isWorldWonder": True, "yields": {"gold": 5, "faith": 2, "culture": 1}},
        {"id": "WONDER_ALHAMBRA", "buildingClass": "WONDER_ALHAMBRA", "name": "Alhambra", "costQuick": 267, "goldMaintenance": 0, "prereqTech": "TECH_CHIVALRY", "isWorldWonder": True, "yields": {"culture": 2}, "culturePct": 20},
        {"id": "WONDER_NOTRE_DAME", "buildingClass": "WONDER_NOTRE_DAME", "name": "Notre Dame", "costQuick": 267, "goldMaintenance": 0, "prereqTech": "TECH_PHYSICS", "isWorldWonder": True, "yields": {"happiness": 10, "faith": 4}},
        {"id": "WONDER_SISTINE_CHAPEL", "buildingClass": "WONDER_SISTINE_CHAPEL", "name": "Sistine Chapel", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_ACOUSTICS", "isWorldWonder": True, "yields": {"culture": 2}, "culturePct": 25},
        {"id": "WONDER_LEANING_TOWER", "buildingClass": "WONDER_LEANING_TOWER", "name": "Leaning Tower of Pisa", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_PRINTING_PRESS", "isWorldWonder": True, "yields": {"culture": 1}, "greatPersonRatePct": 25},
        {"id": "WONDER_FORBIDDEN_PALACE", "buildingClass": "WONDER_FORBIDDEN_PALACE", "name": "Forbidden Palace", "costQuick": 334, "goldMaintenance": 0, "prereqTech": "TECH_BANKING", "isWorldWonder": True, "yields": {"happiness": 4, "culture": 1}},
        {"id": "WONDER_PORCELAIN_TOWER", "buildingClass": "WONDER_PORCELAIN_TOWER", "name": "Porcelain Tower", "costQuick": 417, "goldMaintenance": 0, "prereqTech": "TECH_ARCHITECTURE", "isWorldWonder": True, "yields": {"science": 4, "culture": 1}},
        {"id": "WONDER_TAJ_MAHAL", "buildingClass": "WONDER_TAJ_MAHAL", "name": "Taj Mahal", "costQuick": 417, "goldMaintenance": 0, "prereqTech": "TECH_ARCHITECTURE", "isWorldWonder": True, "yields": {"happiness": 4, "culture": 2}},
        {"id": "WONDER_BIG_BEN", "buildingClass": "WONDER_BIG_BEN", "name": "Big Ben", "costQuick": 500, "goldMaintenance": 0, "prereqTech": "TECH_INDUSTRIALIZATION", "isWorldWonder": True, "yields": {"gold": 4, "culture": 1}},
        {"id": "WONDER_BRANDENBURG_GATE", "buildingClass": "WONDER_BRANDENBURG_GATE", "name": "Brandenburg Gate", "costQuick": 500, "goldMaintenance": 0, "prereqTech": "TECH_RIFLING", "isWorldWonder": True, "yields": {"culture": 1}},
        {"id": "WONDER_EIFFEL_TOWER", "buildingClass": "WONDER_EIFFEL_TOWER", "name": "Eiffel Tower", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RADIO", "isWorldWonder": True, "yields": {"happiness": 5, "culture": 2}},
        {"id": "WONDER_STATUE_OF_LIBERTY", "buildingClass": "WONDER_STATUE_OF_LIBERTY", "name": "Statue of Liberty", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_REPLACEABLE_PARTS", "isWorldWonder": True, "yields": {"production": 6, "culture": 2}},
        {"id": "WONDER_KREMLIN", "buildingClass": "WONDER_KREMLIN", "name": "Kremlin", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RAILROAD", "isWorldWonder": True, "yields": {"culture": 2}, "cityDefenseBonus": 12},
        {"id": "WONDER_NEUSCHWANSTEIN", "buildingClass": "WONDER_NEUSCHWANSTEIN", "name": "Neuschwanstein", "costQuick": 707, "goldMaintenance": 0, "prereqTech": "TECH_RAILROAD", "isWorldWonder": True, "yields": {"gold": 6, "culture": 4, "happiness": 4}},
        {"id": "WONDER_SYDNEY_OPERA_HOUSE", "buildingClass": "WONDER_SYDNEY_OPERA_HOUSE", "name": "Sydney Opera House", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_ECOLOGY", "isWorldWonder": True, "requiresCoast": True, "yields": {"culture": 4}, "culturePct": 50},
        {"id": "WONDER_HUBBLE", "buildingClass": "WONDER_HUBBLE", "name": "Hubble Space Telescope", "costQuick": 834, "goldMaintenance": 0, "prereqTech": "TECH_SATELLITES", "isWorldWonder": True, "yields": {"science": 10, "culture": 2}},
    ]
    return {"buildings": buildings}


def build_policies():
    # All 9 Classic Social Policy Trees (Opener + 5 Tenets + Finisher) + 3 Ideologies (Freedom, Order, Autocracy)!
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
        # Ideologies (Tier 1, Tier 2, Tier 3 Tenets — unlocked in Industrial/Modern Era!)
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
            # Pantheons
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

            # Founder Beliefs
            {"id": "BELIEF_TITHE", "category": "Founder", "name": "Tithe", "desc": "+1 Gold for every 4 followers of this Religion (+2 Gold/city).", "effects": {"goldPerCity": 2}},
            {"id": "BELIEF_CHURCH_PROPERTY", "category": "Founder", "name": "Church Property", "desc": "+2 Gold for each city following this Religion.", "effects": {"goldPerCity": 2}},
            {"id": "BELIEF_CEREMONIAL_BURIAL", "category": "Founder", "name": "Ceremonial Burial", "desc": "+1 Global Happiness for every 2 cities following this Religion.", "effects": {"happiness": 3}},
            {"id": "BELIEF_WORLD_CHURCH", "category": "Founder", "name": "World Church", "desc": "+1 Culture for every 5 followers of this Religion.", "effects": {"culturePerCity": 2}},
            {"id": "BELIEF_INITIATION_RITES", "category": "Founder", "name": "Initiation Rites", "desc": "+100 Gold when each city first converts (+1 Gold/city).", "effects": {"goldPerCity": 1}},
            {"id": "BELIEF_PAPAL_PRIMACY", "category": "Founder", "name": "Papal Primacy", "desc": "+15 to Influence resting point with City-States following this Religion.", "effects": {"culturePerCity": 1, "goldPerCity": 1}},

            # Follower Beliefs
            {"id": "BELIEF_PAGODAS", "category": "Follower", "name": "Pagodas", "desc": "Use Faith to purchase Pagodas (+2 Faith, +2 Culture, +2 Happiness).", "effects": {"unlocksBuilding": "BLDG_PAGODA"}},
            {"id": "BELIEF_MOSQUES", "category": "Follower", "name": "Mosques", "desc": "Use Faith to purchase Mosques (+3 Faith, +2 Culture, +1 Happiness).", "effects": {"unlocksBuilding": "BLDG_MOSQUE"}},
            {"id": "BELIEF_CATHEDRALS", "category": "Follower", "name": "Cathedrals", "desc": "Use Faith to purchase Cathedrals (+1 Faith, +2 Culture, +1 Happiness).", "effects": {"unlocksBuilding": "BLDG_CATHEDRAL"}},
            {"id": "BELIEF_RELIGIOUS_COMMUNITY", "category": "Follower", "name": "Religious Community", "desc": "+1% Production for each follower in the city (up to +15%).", "effects": {"prodPerCity": 2}},
            {"id": "BELIEF_FEED_THE_WORLD", "category": "Follower", "name": "Feed the World", "desc": "Shrines and Temples provide +1 Food each (+2 Food/city).", "effects": {"foodPerCity": 2}},
            {"id": "BELIEF_DIVINE_INSPIRATION", "category": "Follower", "name": "Divine Inspiration", "desc": "Each World Wonder provides +2 Faith in the city.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_GURUS", "category": "Follower", "name": "Gurus", "desc": "+2 Production if the city has a Specialist.", "effects": {"prodPerCity": 2}},
            {"id": "BELIEF_SWORDS_PLOWSHARES", "category": "Follower", "name": "Swords into Plowshares", "desc": "+15% faster Growth rate for city when not at war.", "effects": {"foodPerCity": 2}},

            # Enhancer Beliefs
            {"id": "BELIEF_RELIGIOUS_TEXTS", "category": "Enhancer", "name": "Religious Texts", "desc": "Religion spreads 25% faster (50% with Printing Press).", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_ITINERANT_PREACHERS", "category": "Enhancer", "name": "Itinerant Preachers", "desc": "Religion spreads to cities 30% further away.", "effects": {"faithPerCity": 2}},
            {"id": "BELIEF_DEFENDER_FAITH", "category": "Enhancer", "name": "Defender of the Faith", "desc": "+20% Combat Strength near friendly cities that follow this Religion.", "effects": {"combatBonusPct": 15}},
            {"id": "BELIEF_JUST_WAR", "category": "Enhancer", "name": "Just War", "desc": "+20% Combat Strength near enemy cities that follow this Religion.", "effects": {"combatBonusPct": 15}},
        ]
    }


def main():
    write_json("resources.json", build_resources())
    write_json("civilizations.json", build_civilizations())
    write_json("units.json", build_units())
    write_json("buildings.json", build_buildings())
    write_json("policies.json", build_policies())
    write_json("beliefs.json", build_beliefs())
    print("Generated complete BNW + Lekmod rulesets!")


if __name__ == "__main__":
    main()
