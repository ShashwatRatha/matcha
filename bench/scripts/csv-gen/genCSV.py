import random

stocklocate = 13_000
timestamp = 34_200_000
stock = "BSDK    "
attr = "XHUX"
msgTypes = ['A', 'F', 'X', 'D', 'U']
WEIGHTS = [0.16, 0.02, 0.58, 0.14, 0.10]
lastAssgnORN = 1000

liveOrders: list[int] = []
liveShares: list[int] = []
liveSides: list[str] = []

def getPrice(side: str, mp: int, sdev: int, spread: int | None = None, tick: int = 100, hw: int = 10000) -> int:
    if spread is None:
        spread = max(20, int(sdev * 3.5))
    hs = (spread // 2) * tick
    mp = mp - hs if side == 'B' else mp + hs;
    price = (int(random.normalvariate(mp, sdev * tick)) // tick) * tick
    low, high = mp - hw * tick, mp + hw * tick
    return max(low, min(high, price))

def refreshLive() -> None:
    global liveOrders, liveShares, liveSides
    liveOrders = []
    liveShares = []
    liveSides = []

def addOrder(orn: int, shares: int, side: str) -> None:
    liveOrders.append(orn)
    liveShares.append(shares)
    liveSides.append(side)

def removeOrder(idx: int) -> tuple:
    liveOrders[idx], liveOrders[-1] = liveOrders[-1], liveOrders[idx]
    liveShares[idx], liveShares[-1] = liveShares[-1], liveShares[idx]
    liveSides[idx], liveSides[-1] = liveSides[-1], liveSides[idx]
    return (liveOrders.pop(), liveShares.pop(), liveSides.pop())

def getRandOrder() -> tuple | None:
    if not liveOrders:
        return None
    return removeOrder(random.randint(0, len(liveOrders) - 1))

def generateCSV(basePrice: int = 1_000_000, slots: int = 20, filename: str = "test.csv", msgNum: int = 1_000_000, w: list[float] = WEIGHTS) -> None:
    global lastAssgnORN, liveOrders, liveShares, liveSides
    with open(file=filename, mode="w", encoding="utf-8", newline="") as f:
        while msgNum > 0:
            boundsCrossed, lines = False, 0
            trackNum = 1
            msgInPkt = min(random.randint(1, msgNum), 65000)
            msgNum -= msgInPkt
            pkt = ""
            while msgInPkt > 0:
                if lastAssgnORN > 2 ** 60:
                    boundsCrossed = True
                    break
                t = random.choices(msgTypes, weights=w, k=1)[0] if liveOrders else 'A'
                msg = ""
                if t == 'A' or t == 'F':
                    bs = random.choice("BS")
                    orderRN = lastAssgnORN
                    shares = random.randint(50, 1000)
                    addOrder(orderRN, shares, bs)
                    price = getPrice(bs, basePrice, slots)
                    lastAssgnORN += 1
                    msg = f"{t},{stocklocate},{trackNum},{timestamp},{orderRN},,{bs},{shares},{price},{stock},"
                    if t == 'F':
                        msg += f"{attr}"

                elif t == 'X':
                    x = getRandOrder()
                    if x:
                        orderRN, maxShares, side = x
                        shares = random.randint(1, maxShares)
                        if shares != maxShares:
                            addOrder(orderRN, maxShares - shares, side)
                        msg = f"{t},{stocklocate},{trackNum},{timestamp},{orderRN},,,{shares},,,"
                
                elif t == 'D':
                    d = getRandOrder()
                    if d:
                        orn, _, _= d
                        msg = f"{t},{stocklocate},{trackNum},{timestamp},{orn},,,,,,"

                else:
                    u = getRandOrder()
                    if u:
                        old, _, side = u
                        new = lastAssgnORN
                        shares, price = random.randint(50, 1000), getPrice(side, basePrice, slots)
                        addOrder(new, shares, side)
                        msg = f"{t},{stocklocate},{trackNum},{timestamp},{old},{new},,{shares},{price},,"
                        lastAssgnORN += 1
                
                pkt += (msg + "\n")
                msgInPkt -= 1
                lines += 1

            f.write(f"{lines}\n")
            f.write(pkt)
            if boundsCrossed:
                break
