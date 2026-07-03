import random, argparse

stocklocate = 13_000
timestamp = 34_200_000
stock = "BSDK    "
attr = "XHUX"
liveOrders = []
liveShares = []
msgTypes = ['A', 'F', 'X', 'D', 'U']
weights = [0.16, 0.02, 0.58, 0.14, 0.10]
lastAssgnORN = 1000

def getPrice(mp: int, sdev: int, tick: int = 100, hw: int = 10000) -> int:
    price = (int(random.normalvariate(mp, sdev * tick)) // tick) * tick
    low, high = mp - hw * tick, mp + hw * tick
    return max(low, min(high, price))

def addOrder(orn: int, shares: int) -> None:
    liveOrders.append(orn)
    liveShares.append(shares)

def removeOrder(idx: int) -> tuple:
    liveOrders[idx], liveOrders[-1] = liveOrders[-1], liveOrders[idx]
    liveShares[idx], liveShares[-1] = liveShares[-1], liveShares[idx]
    return (liveOrders.pop(), liveShares.pop())

def getRandOrder() -> tuple | None:
    if not liveOrders:
        return None
    return removeOrder(random.randint(0, len(liveOrders) - 1))

def generateCSV(basePrice: int = 1_000_000, slots: int = 20, filename: str = "test.csv", msgNum: int = 1_000_000) -> None:
    global lastAssgnORN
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
                t = random.choices(msgTypes, weights=weights, k=1)[0] if liveOrders else 'A'
                msg = ""
                if t == 'A' or t == 'F':
                    orderRN = lastAssgnORN
                    shares = random.randint(50, 1000)
                    addOrder(orderRN, shares)
                    price = getPrice(basePrice, slots)
                    lastAssgnORN += 1
                    bs = random.choice("BS")
                    msg = f"{t},{stocklocate},{trackNum},{timestamp},{orderRN},,{bs},{shares},{price},{stock},"
                    if t == 'F':
                        msg += f"{attr}"

                elif t == 'X':
                    x = getRandOrder()
                    if x:
                        orderRN, maxShares = x
                        shares = random.randint(1, maxShares)
                        msg = f"{t},{stocklocate},{trackNum},{timestamp},{orderRN},,,{shares},,,"
                
                elif t == 'D':
                    d = getRandOrder()
                    if d:
                        orn, _ = d
                        msg = f"{t},{stocklocate},{trackNum},{timestamp},{orn},,,,,,"

                else:
                    u = getRandOrder()
                    if u:
                        old, _ = u
                        new = lastAssgnORN
                        shares, price = random.randint(50, 1000), getPrice(basePrice, slots)
                        msg = f"{t},{stocklocate},{trackNum},{timestamp},{old},{new},,{shares},{price},,"
                        lastAssgnORN += 1
                
                pkt += (msg + "\n")
                msgInPkt -= 1
                lines += 1

            f.write(f"{lines}\n")
            f.write(pkt)
            if boundsCrossed:
                break

def getWeights():
    global weights
    userInput = input("Enter weights for (A, F, X, D, U) in order (Blank input results in default weights being used):")
    if userInput:
        try:
            tmp = [float(i) for i in userInput.split()]
        except ValueError:
            print('Improper input; using default weights.')
            return

        if len(tmp) != len(weights):
            print('Wrong number of weights specified; using default weights')
        else:
            weights = tmp

def main():
    parser = argparse.ArgumentParser(
            description="Generate CSV-file for ITCH5.0 bin-generator"
            )
    parser.add_argument(
            '--bp',
            type=int,
            default=1000000,
            help='Base market price for normal distribution of prices'
            )
    parser.add_argument(
            '--slots',
            type=int,
            default=20,
            help='Standard deviation marker for price distribution'
            )
    parser.add_argument(
            '--filename',
            type=str,
            default='examples/book.csv',
            help='Filename for the output csv (mention directory path if needed)'
            )
    parser.add_argument(
            '--num',
            type=int,
            default=1_000_000,
            help='Number of messages to create'
            )

    args = parser.parse_args()

    getWeights()

    generateCSV(
            basePrice=args.bp,
            slots=args.slots,
            filename=args.filename,
            msgNum=args.num
            )

if __name__ == '__main__':
    main()
