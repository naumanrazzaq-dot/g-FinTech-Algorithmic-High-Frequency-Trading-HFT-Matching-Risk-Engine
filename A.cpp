#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class MarginBreachException : public exception {
private:
    string riskAlert;

public:
    MarginBreachException(string alert) : riskAlert(alert) {}

    const char* what() const noexcept override {
        return riskAlert.c_str();
    }
};

template <typename T>
class LatencyTickBuffer {
private:
    T roundTripMicroSec[3];
    int count;

public:
    LatencyTickBuffer() : count(0) {}

    void logExecutionTick(T val) {
        if (count < 3) {
            roundTripMicroSec[count++] = val;
        }
    }

    T getMinLatency() const {
        if (count == 0) {
            return 0;
        }
        T fastest = roundTripMicroSec[0];
        for (int i = 1; i < count; i++) {
            if (roundTripMicroSec[i] < fastest) {
                fastest = roundTripMicroSec[i];
            }
        }
        return fastest;
    }
};

class PrimeLiquidityPool {
private:
    string venueCode;
    double availableDepthMillions;

public:
    PrimeLiquidityPool(string code, double depth)
        : venueCode(code), availableDepthMillions(depth) {}

    void verifyOrderBookDepth() const {
        cout << "Routed to Dark Pool Venue [" << venueCode << "] (Book Depth: $"
             << fixed << setprecision(1) << availableDepthMillions << "M)." << endl;
    }
};

class CircuitBreakerWatchdog {
private:
    double slippageBps;

public:
    CircuitBreakerWatchdog(double bps) : slippageBps(bps) {}

    void checkVolatilityHalts() const {
        if (slippageBps > 15.0) {
            throw MarginBreachException("CIRCUIT BREAKER: Market slippage exceeded 15.0 bps volatility cap.");
        }
        cout << "Volatility circuit breaker nominal at " << fixed << setprecision(1)
             << slippageBps << " bps slippage." << endl;
    }
};

class TradingEngineNode {
protected:
    string strategyID;
    bool tradingEnabled;

public:
    static int activeDesks;

    TradingEngineNode(string id) : strategyID(id), tradingEnabled(true) {
        activeDesks++;
    }

    virtual ~TradingEngineNode() {
        activeDesks--;
    }

    virtual void executeMarketSweep() = 0;

    friend class ExchangeRiskOfficer;

    friend ostream& operator<<(ostream& out, const TradingEngineNode& node) {
        out << "[Quant Desk: " << node.strategyID << " | Book: " << (node.tradingEnabled ? "LIVE" : "FROZEN") << "]";
        return out;
    }
};

int TradingEngineNode::activeDesks = 0;

class OrderBookRouterModule : virtual public TradingEngineNode {
protected:
    int ordersPerSecond;

public:
    OrderBookRouterModule(string id, int ops)
        : TradingEngineNode(id), ordersPerSecond(ops) {}

    void verifyFixProtocolFeed() {
        cout << "FIX 5.0 matching router [" << strategyID << "] throughput: "
             << ordersPerSecond << " orders/sec." << endl;
    }
};

class MarginRiskModule : virtual public TradingEngineNode {
protected:
    double leverageRatio;

public:
    MarginRiskModule(string id, double lev)
        : TradingEngineNode(id), leverageRatio(lev) {}

    void auditCollateralExposure() {
        if (leverageRatio > 10.0) {
            throw MarginBreachException("MARGIN CALL: Intraday leverage exceeded 10.0x prime broker ceiling.");
        }
        cout << "Real-time VAR risk engine [" << strategyID << "] leverage ratio: "
             << fixed << setprecision(1) << leverageRatio << "x." << endl;
    }
};

class AlgorithmicMarketMaker : public OrderBookRouterModule, public MarginRiskModule {
private:
    CircuitBreakerWatchdog watchdog;
    PrimeLiquidityPool* liquidityVenue;
    LatencyTickBuffer<double> wireLatencyLog;
    double realizedPnLThousands;

public:
    AlgorithmicMarketMaker(string id, int ops, double lev, double slippage, PrimeLiquidityPool* venue, double pnl)
        : TradingEngineNode(id),
          OrderBookRouterModule(id, ops),
          MarginRiskModule(id, lev),
          watchdog(slippage),
          liquidityVenue(venue),
          realizedPnLThousands(pnl) {
        wireLatencyLog.logExecutionTick(14.2);
        wireLatencyLog.logExecutionTick(11.8);
        wireLatencyLog.logExecutionTick(12.5);
    }

    ~AlgorithmicMarketMaker() {
        cout << "Desk " << strategyID << " open limit orders canceled and positions flattened." << endl;
    }

    AlgorithmicMarketMaker& operator+=(double arbitrageProfit) {
        realizedPnLThousands += arbitrageProfit;
        return *this;
    }

    bool operator>(const AlgorithmicMarketMaker& other) const {
        return this->realizedPnLThousands > other.realizedPnLThousands;
    }

    void executeMarketSweep() override {
        cout << "\n--- HFT Quant Desk Telemetry: " << *this << " ---" << endl;
        if (liquidityVenue != nullptr) {
            liquidityVenue->verifyOrderBookDepth();
        }
        watchdog.checkVolatilityHalts();
        verifyFixProtocolFeed();
        auditCollateralExposure();
        cout << "Fastest Wire-to-Wire Tick: " << fixed << setprecision(1) << wireLatencyLog.getMinLatency() << " us" << endl;
        cout << "Session Realized PnL: $" << setprecision(2) << realizedPnLThousands << "K" << endl;
    }
};

class ExchangeRiskOfficer {
public:
    void triggerKillSwitch(TradingEngineNode& node) {
        node.tradingEnabled = false;
        cout << "Risk Officer Override -> Exchange kill-switch engaged on " << node.strategyID << endl;
    }
};

int main() {
    PrimeLiquidityPool nyseDarkPool("NASDAQ-INET-01", 840.5);

    AlgorithmicMarketMaker* deskAlpha = new AlgorithmicMarketMaker("STAT-ARB-ALPHA", 48000, 6.5, 4.2, &nyseDarkPool, 128.40);
    AlgorithmicMarketMaker* deskBeta = new AlgorithmicMarketMaker("DELTA-NEUTRAL-B", 52000, 12.8, 6.0, &nyseDarkPool, 164.90);

    *deskAlpha += 18.60;

    TradingEngineNode* tradingFloor[2] = { deskAlpha, deskBeta };

    for (int i = 0; i < 2; i++) {
        try {
            tradingFloor[i]->executeMarketSweep();
        } catch (const MarginBreachException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    if (*deskBeta > *deskAlpha) {
        cout << "\nPnL Benchmark: DELTA-NEUTRAL-B posted higher gross session profit before risk halt." << endl;
    }

    ExchangeRiskOfficer riskOfficer;
    riskOfficer.triggerKillSwitch(*deskAlpha);

    cout << "\nActive Trading Desks: " << TradingEngineNode::activeDesks << endl;

    for (int i = 0; i < 2; i++) {
        delete tradingFloor[i];
    }

    cout << "Active Desks After Market Close: " << TradingEngineNode::activeDesks << endl;

    return 0;
}
