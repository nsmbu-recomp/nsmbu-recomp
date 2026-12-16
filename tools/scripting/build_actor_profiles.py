#!/usr/bin/env python3
"""Build actor profile JSON from vendored ProfileInfo.cpp (USA decomp symbols)."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROFILE_CPP = ROOT / "vendor/decomp/src/actor/ProfileInfo.cpp"
OUT_NSMBU = Path(__file__).resolve().parent / "nsmbu" / "actor_profiles.json"
OUT_DOCS = ROOT / "docs/game/player/actor-profiles.json"

_CONST_RE = re.compile(r"const s32 ProfileInfo::cProfileID_(\w+)\s*=\s*(\d+);")
_HEX_SYM = re.compile(r"^[0-9A-F]{3}$")

# Decomp symbol -> English name for scripts and issues. Keys match ProfileInfo symbols.
ENGLISH: dict[str, str] = {
    "MiniGameMgr": "minigame manager",
    "MiniGameMgrRDash": "Luigi U minigame manager",
    "ShuffleBlockMgr": "shuffle block manager",
    "SlotMgr": "slot minigame manager",
    "CoinmakiMgr": "Coin Battle manager",
    "ShootingStar": "shooting star",
    "StaffRollMgr": "staff roll manager",
    "StaffRollMgrRDash": "Luigi U staff roll manager",
    "ElasticKinokoParent": "bounce mushroom parent",
    "FloorGyration": "floor spinner",
    "PairObjChild": "paired object child",
    "KinokoLift": "lift mushroom",
    "KinokoLiftColor": "colored lift mushroom",
    "LiftZenStar": "super star lift",
    "BgActorYukaMario": "Mario floor shadow",
    "KillerHoudai": "Big Bertha",
    "StretchKillerHoudai": "stretch Big Bertha",
    "MagnumKillerHoudai": "magnum Big Bertha",
    "MagnumKillerHoudaiDown": "magnum Big Bertha (down)",
    "SearchKillerHoudai": "search Big Bertha",
    "SearchMagnumKillerHoudai": "search magnum Big Bertha",
    "SearchMagnumKillerHoudaiDown": "search magnum Big Bertha (down)",
    "MagnumKillerHoudaiRDash": "Luigi U magnum Big Bertha",
    "MagnumKillerHoudaiDownRDash": "Luigi U magnum Big Bertha (down)",
    "SearchMagnumKillerHoudaiRDash": "Luigi U search magnum Big Bertha",
    "SearchMagnumKillerHoudaiDownRDash": "Luigi U search magnum Big Bertha (down)",
    "Intermittent": "timed platform",
    "IntermittentPermanent": "timed platform (permanent)",
    "WaterIntermittent": "water timed platform",
    "WaterIntermittentPermanent": "water timed platform (permanent)",
    "WaterIntermittentPermanentRD3_3": "water timed platform (Luigi 3-3)",
    "WaterIntermittentBossChild": "boss water platform child",
    "YoganIntermittent": "lava timed platform",
    "ObjPipeDownNG": "vertical pipe (blocked)",
    "LineSpinLift": "line spin lift",
    "LineSpinLiftParentRDash": "Luigi U line spin lift parent",
    "LineSpinLiftChildRDash": "Luigi U line spin lift child",
    "SnakeBlock": "snake block",
    "FloorHoleDokan": "floor pipe hole",
    "Maruta": "log",
    "Burner": "burner",
    "PlayerIce": "player ice block",
    "TarzanIvy": "swinging vine",
    "ShuffleBlock": "shuffle block",
    "KokoopaShipWarpCannon": "airship warp cannon",
    "KoopaShutter": "castle shutter",
    "PeachFinalCastleKoopaJrLift": "Peach castle lift (Koopalings)",
    "PeachFinalCastleKoopaJrLiftHmove": "Peach castle moving lift",
    "PeachFinalCastleKoopaJrLiftPairObj": "Peach castle lift pair",
    "RoyLiftWakiStep": "Roy lift step",
    "WendyFloor": "Wendy boss floor",
    "IggyRoom": "Iggy boss room",
    "Block": "generic block",
    "ActorBlockRenga": "brick block",
    "ActorBlockMakeDRC": "question block (Mario marker)",
    "ObjPipeDown": "vertical pipe (enter)",
    "ObjPipeDownGroup": "vertical pipe group",
    "SwitchHatenaButton": "? switch button",
    "SwitchPbutton": "P switch",
    "SwitchPbuttonRDash": "Luigi U P switch",
    "SwitchPbuttonNoWallKick": "P switch (no wall kick)",
    "IcicleBig": "large icicle",
    "LemmyBall": "Lemmy magic ball",
    "LemmyBomb": "Lemmy bomb",
    "PentaroIce": "Penguin ice hazard",
    "KameckIce": "Magikoopa ice block",
    "WendyIcicle": "Wendy icicle",
    "PeachFinalCastleKoopaJrClown": "Peach castle Jr. clown car",
    "BoxingKoopaJrClown": "Roy boxing Jr. clown car",
    "FinalKoopaJrClown": "Bowser Jr. clown car (finale)",
    "FinalKoopa": "Bowser (finale)",
    "FireBar": "fire bar",
    "FireBarSync": "synced fire bar",
    "ActorCoin": "coin",
    "BlueCoin": "blue coin",
    "CoinmakiCoin": "Coin Battle coin",
    "Yoshi": "rideable Yoshi",
    "TottenPlayer": "inactive player",
    "PlayerObject": "player character",
    "SlotChibiYoshi": "slot minigame baby Yoshi",
    "QuestPrizeItem": "challenge prize item",
    "Kuribo": "Goomba",
    "Kakibo": "Galoomba",
    "PataKuribo": "Paragoomba",
    "IceBall": "ice ball",
    "IceBallPakkun": "Piranha Plant ice ball",
    "FireBallPlayer": "player fireball",
    "FireBallPakkun": "Piranha Plant fireball",
    "YoshiFire": "Yoshi fireball",
    "Nokonoko": "Koopa Troopa",
    "MechaKoopa": "Mechakoopa",
    "FireBallKeronpa": "Podoboo fireball",
    "FireBallKeronpaRDash": "Luigi U Podoboo fireball",
    "FireSnake": "fire snake",
    "Kazandan": "Bob-omb",
    "BgCenter": "background center",
    "Kinoko": "Super Mushroom",
    "FireFlower": "Fire Flower",
    "MameKinoko": "Mini Mushroom",
    "IceFlower": "Ice Flower",
    "Propeller": "Propeller Mushroom",
    "Penguin": "Penguin Suit",
    "OneUpKinoko": "1-Up Mushroom",
    "Musasabi": "Flying Squirrel power-up (Super Acorn)",
    "SuperMoon": "Super Acorn (moon)",
    "TitleDemoItem": "title demo item",
    "Spanner": "wrench",
    "SearchKiller": "search killer enemy",
    "WakiSearchMagKiller": "magnum killer helper",
    "GabonRock": "rock",
    "RockGabonRock": "falling rock",
    "SeichanSnowBall": "snowball",
    "Woochan": "Wiggler",
    "Bubble": "bubble",
    "BubbleSync": "synced bubble",
    "BubbleRDash": "Luigi U bubble",
    "BubbleSyncRDash": "Luigi U synced bubble",
    "Bun": "Bullies (generic)",
    "BunW2": "Bullies (world 2)",
    "BunW3": "Bullies (world 3)",
    "BunW4": "Bullies (world 4)",
    "BunW5": "Bullies (world 5)",
    "BunW6": "Bullies (world 6)",
    "BunDemo": "Bullying demo",
    "KokoopaDemo": "Koopa demo",
    "KoopaJrDemo": "Bowser Jr. demo",
    "KameckDemo": "Magikoopa demo",
    "BossKKDemo": "Kamek demo",
    "PeachFinalCastleKoopaJrDemo": "Peach castle Jr. demo",
    "KoopaDemo": "Bowser demo",
    "FinalKoopaDemo": "finale Bowser demo",
    "PeachDemo": "Peach demo",
    "Larry": "Larry Koopa",
    "KokoopaSearchFire": "airship search fire",
    "Lemmy": "Lemmy Koopa",
    "Morton": "Morton Koopa",
    "MortonSanbo": "Morton pillar stack",
    "MortonSanboParts": "Morton pillar part",
    "Wendy": "Wendy O. Koopa",
    "WendyRing": "Wendy magic ring",
    "Ludwig": "Ludwig von Koopa",
    "LudwigAlterEgo": "Ludwig decoy",
    "Iggy": "Iggy Koopa",
    "IggyMagic": "Iggy magic",
    "Woogan": "Lava Bubble",
    "Roy": "Roy Koopa",
    "RoyLiftWaki": "Roy lift helper",
    "BossKK": "Kamek",
    "BossKKThunder": "Kamek thunder",
    "Kameck": "Magikoopa",
    "KameckIceConfig": "Magikoopa ice config",
    "KameckWarpPos": "Magikoopa warp marker",
    "KameckMagic": "Magikoopa magic",
    "PeachFinalCastleKoopaJr": "Peach castle Bowser Jr.",
    "Koopa": "Bowser",
    "KoopaFireWaki": "Bowser fire helper",
    "KoopaFire": "Bowser fire breath",
    "DemoKoopaJrClown": "demo Jr. clown car",
    "DemoKoopaJr": "demo Bowser Jr.",
    "BunDemoKameck": "demo Bully Kamek",
    "KoopaDemoKameck": "demo Bowser Kamek",
    "BossKKDemoKameck": "demo Kamek (boss)",
    "BossKKDemoKK": "demo Kamek puppet",
    "FinalKoopaFire": "finale Bowser fire",
    "FinalKoopaJr": "finale Bowser Jr.",
    "FinalKoopaJrFire": "finale Bowser Jr. fire",
    "FinalBomhei": "finale Bob-omb cannon",
    "KokoopaShipLemmy": "Lemmy airship",
    "KokoopaShipMorton": "Morton airship",
    "KokoopaShipLarry": "Larry airship",
    "KokoopaShipWendy": "Wendy airship",
    "KokoopaShipIggy": "Iggy airship",
    "KokoopaShipRoy": "Roy airship",
    "KokoopaShipLudwig": "Ludwig airship",
    "Peach": "Peach",
    "FinalDVPeach": "finale Peach (distant view)",
    "FinalDVShutter": "finale shutter",
    "Hammer": "Hammer Bro",
    "Boomerang": "Boomerang Bro",
    "FireBallBros": "Fire Bro fireball",
    "IceBallBros": "Ice Bro ice ball",
    "MegaHammer": "Sledge Bro",
    "BattleItem": "battle item",
    "VsBattleItem": "versus battle item",
    "KoopaJrFire": "Bowser Jr. fireball",
    "KoopaJrBall": "Bowser Jr. ball",
    "UnderwaterKoopaJr": "underwater Bowser Jr.",
    "UnderwaterKoopaJrClown": "underwater Jr. clown car",
    "UnderwaterKoopaJrRetreatPos": "underwater Jr. retreat point",
    "BoxingKoopaJr": "Roy boxing Bowser Jr.",
    "BoxingKoopaJrPostBattleDemo": "Roy boxing Jr. post-battle",
    "BoxingKoopaJrClownPostBattleDemo": "Roy boxing clown post-battle",
    "MiniGamePanelItem": "minigame panel item",
    "SlotItem": "slot item",
    "CoinmakiCannon": "Coin Battle cannon",
    "CoinmakiItem": "Coin Battle item",
    "MiniGameKinopio": "minigame Toad",
    "StaffRollChibiYoshiChar": "staff roll baby Yoshi",
    "StaffRollChibiYoshiBalloon": "staff roll balloon Yoshi",
    "StaffRollChibiYoshiBalloonCheer": "staff roll balloon Yoshi (cheer)",
    "StaffRollChibiYoshiLight": "staff roll light Yoshi",
    "StaffRollChibiYoshiLightCheer": "staff roll light Yoshi (cheer)",
    "StaffRollAwaChar": "staff roll bubble Yoshi",
    "StaffRollAwaCoin": "staff roll coin",
    "StaffRollTottenKun": "staff roll idle character",
    "RealizeFeverStar": "fever star",
    "Star": "Super Star",
    "CourseSelectPlayer": "map player avatar",
    "CourseSelectPlayer2PSub": "map second player avatar",
    "CourseSelectChibiYoshi": "map baby Yoshi",
    "CourseSelectCamera": "map camera",
    "CourseSelectCastle": "map castle",
    "CourseSelectToride": "map fortress",
    "CourseSelectKinokoHouse1up": "map 1-Up house",
    "CourseSelectKinokoHouseShuffle": "map shuffle house",
    "CourseSelectKinokoHouseSlot": "map slot house",
    "CourseSelectPeachGates1st": "map Peach gates (first)",
    "CourseSelectPeachGates2nd": "map Peach gates (second)",
    "CourseSelectCoursePoint": "map course node",
    "CourseSelectWorldMoveDokan": "map world pipe",
    "CourseSelectW8Cloud": "map world 8 cloud",
    "CourseSelectGhost": "map ghost house",
    "CourseSelectW2Bros": "map Hammer Bros",
    "CourseSelectShipW1": "map world 1 airship",
    "CourseSelectShipW2": "map world 2 airship",
    "CourseSelectShipW3": "map world 3 airship",
    "CourseSelectShipW4": "map world 4 airship",
    "CourseSelectShipW5": "map world 5 airship",
    "CourseSelectShipW6": "map world 6 airship",
    "CourseSelectShipW7": "map world 7 airship",
    "CourseSelectShipW8": "map world 8 airship",
    "CourseSelectShipW8Broken": "map broken world 8 airship",
    "CourseSelectSurrender": "map Nabbit surrender",
    "CourseSelectSwitchA": "map switch A",
    "CourseSelectSwitchB": "map switch B",
    "CourseSelectTeresa": "map Boo",
    "CourseSelectOpeningKameck": "map opening Kamek",
    "CourseSelectTorideBoss": "map fortress boss",
    "CourseSelectPakkun": "map Piranha Plant",
    "CourseSelectShadowFirstDemoKinopio": "map intro Toad",
    "CourseSelectTobiPuku": "map Cheep Cheep",
    "CourseSelectChorobon": "map Monty Mole",
    "CourseSelectW7Item": "map world 7 item",
    "CourseSelectW5Teresa": "map world 5 Boo",
    "CourseSelectFlag": "map flag",
    "CourseSelectMusasabi": "map Super Acorn",
    "CourseSelectWPillar": "map pillar",
    "CourseSelectW7Bridge": "map world 7 bridge",
    "CourseSelectMiiBalloon": "map Mii balloon",
    "CourseSelectPenguin": "map penguin",
    "CourseSelectW4Item": "map world 4 item",
    "CourseSelectW2Kuribo": "map Goomba",
    "CourseSelectPakkunBig": "map big Piranha Plant",
    "CourseSelectShadowKunIcon": "map Nabbit icon",
    "CourseSelectDekaUnira": "map Big Urchin",
    "CourseSelectTomb": "map tomb",
    "CourseSelectShadowFirstDemoShadowKun": "map Nabbit intro",
    "CourseSelectKotsuCoaster": "map roller coaster",
    "CourseSelectKoopaJr": "map Bowser Jr.",
    "CourseSelectPeach": "map Peach",
    "CourseSelectW1Item": "map world 1 item",
    "CourseSelectStarGate": "map Superstar Road gate",
    "CourseSelectEventAssistant": "map event assistant",
}


def _group(symbol: str) -> str:
    if symbol in ("PlayerObject", "TottenPlayer", "Yoshi"):
        return "player"
    if symbol.startswith("CourseSelect"):
        return "map"
    if "Demo" in symbol or symbol.endswith("Demo"):
        return "demo"
    if symbol.endswith("Mgr"):
        return "manager"
    if symbol in ENGLISH:
        low = ENGLISH[symbol].lower()
        if "koopa" in low and "troopa" not in low and "jr" not in low:
            if "larry" in low or "morton" in low or "lemmy" in low or "wendy" in low:
                return "boss"
            if "bowser" in low or "finale" in low or "boxing" in low:
                return "boss"
        if any(x in low for x in ("goomba", "galoomba", "paragoomba", "piranha", "hammer bro", "magikoopa", "wiggler", "bob-omb", "mechakoopa", "koopa troopa", "big bertha", "bullies")):
            return "enemy"
        if "mushroom" in low or "flower" in low or "star" in low or "acorn" in low or "penguin" in low or "propeller" in low:
            return "item"
        if "fireball" in low or "ice ball" in low:
            return "projectile"
        if "bowser jr" in low or "kamek" in low or "magikoopa" in low:
            return "boss"
    if "Koopa" in symbol or "Kameck" in symbol or "BossKK" in symbol or "Morton" in symbol or "Ludwig" in symbol:
        return "boss"
    if "Kuribo" in symbol or "Pakkun" in symbol or "Hammer" in symbol or "Nokonoko" in symbol:
        return "enemy"
    if _HEX_SYM.match(symbol):
        return "reserved"
    return "course"


def parse_profiles(cpp: Path) -> list[dict]:
    text = cpp.read_text()
    seen: dict[int, str] = {}
    for sym, num in _CONST_RE.findall(text):
        seen[int(num)] = sym
    rows = []
    for pid in sorted(seen):
        sym = seen[pid]
        english = ENGLISH.get(sym)
        rows.append(
            {
                "id": pid,
                "symbol": sym,
                "english": english,
                "group": _group(sym),
            }
        )
    return rows


def build_payload(cpp: Path) -> dict:
    profiles = parse_profiles(cpp)
    return {
        "version": 1,
        "source": "vendor/decomp/src/actor/ProfileInfo.cpp",
        "profile_count": len(profiles),
        "named_english_count": sum(1 for p in profiles if p.get("english")),
        "profiles": profiles,
    }


def write_outputs(payload: dict) -> None:
    data = json.dumps(payload, indent=2, ensure_ascii=False) + "\n"
    OUT_NSMBU.write_text(data, encoding="utf-8")
    OUT_DOCS.write_text(data, encoding="utf-8")


def main() -> int:
    if not PROFILE_CPP.is_file():
        print(f"missing {PROFILE_CPP}", file=sys.stderr)
        return 1
    payload = build_payload(PROFILE_CPP)
    write_outputs(payload)
    print(f"wrote {payload['profile_count']} profiles ({payload['named_english_count']} with English)")
    print(OUT_NSMBU)
    print(OUT_DOCS)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())