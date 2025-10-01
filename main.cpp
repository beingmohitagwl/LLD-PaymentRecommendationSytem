#include <algorithm>
#include <iostream>
#include <unordered_set>
#include <vector>

typedef enum PaymentInstrumentType {
    CREDIT_CARD = 0,
    DEBIT_CARD = 1,
    UPI = 2,
    NET_BANKING = 3
};

class PaymentInstrument {
private:
    static int id;
    int paymentInstrumentId;
    PaymentInstrumentType type;
    std::string issuer;
    int transactionLimit;
    int relevanceScore;

public:
    PaymentInstrument(PaymentInstrumentType type, std::string iss, int tL, int rS) :
        paymentInstrumentId(id++),
        type(type),
        issuer(std::move(iss)),
        transactionLimit(tL),
        relevanceScore(rS) {}

    [[nodiscard]] PaymentInstrumentType getType() const { return type; }

    [[nodiscard]] int getTransactionLimit() const { return transactionLimit; }

    [[nodiscard]] int getRelevanceScore() const { return relevanceScore; }

    void print() const {
        std::cout << "Payment Instrument ID: " << id << "\t type: " << type << "\t issuer: " << issuer << std::endl;
    }
};

class UserContext {
    int userId;
    bool isUPIEnabled;
    std::vector<PaymentInstrument> paymentInstruments;

public:
    UserContext(int id, bool upi, std::vector<PaymentInstrument> instruments) :
        userId(id),
        isUPIEnabled(upi),
        paymentInstruments(std::move(instruments)) {}

    [[nodiscard]] bool isUpiEnabled() const { return isUPIEnabled; }

    [[nodiscard]] std::vector<PaymentInstrument> getPaymentInstruments() const { return paymentInstruments; }
};

typedef enum ProductType {
    CREDIT_CARD_BILL = 0,
    OTHER_BILL = 1,
    ECOMMERCE = 2,
    INVENTORY = 3,
};

class Product {
    static int id;
    int productId;
    ProductType productType;
    int productPrice;

public:
    Product(ProductType type, int price) : productId(id++), productType(type), productPrice(price) {}

    [[nodiscard]] ProductType getProductType() const { return productType; }
};

class Cart {
    static int id;
    int cardId;
    int totalAmount;
    std::vector<Product> products;

public:
    Cart() : cardId(id++), totalAmount(0) {}

    void addProduct(Product& product) {
        products.emplace_back(product);
    }

    [[nodiscard]] int getTotalAmount() const { return totalAmount; }

    std::unordered_set<ProductType> getAllProductType() {
        std::unordered_set<ProductType> type;
        std::ranges::for_each(products, [&type](const Product& product) {
            type.emplace(product.getProductType());
        });

        return type;
    }
};

class PaymentRule {
public:
    virtual ~PaymentRule() = default;
    virtual bool isApplicable(Cart& cart, UserContext& userContext, PaymentInstrument& paymentInstrument) = 0;
};

class RegulatoryRule final : public PaymentRule {
public:
    RegulatoryRule() = default;

    bool isApplicable(Cart& cart, UserContext& userContext, PaymentInstrument& paymentInstrument) override {
        if (const auto productTypes = cart.getAllProductType();
            productTypes.contains(ProductType::CREDIT_CARD_BILL)
            and paymentInstrument.getType() == PaymentInstrumentType::CREDIT_CARD) {
            return false;
        }

        return true;
    }
};

class TransactionLimitRule final : public PaymentRule {
public:
    TransactionLimitRule() = default;

    bool isApplicable(Cart &cart, UserContext &userContext, PaymentInstrument &paymentInstrument) override {
        return (cart.getTotalAmount() <= paymentInstrument.getTransactionLimit());
    }
};

class DeviceRule final : public PaymentRule {
public:
    DeviceRule() = default;

    bool isApplicable(Cart &cart, UserContext &userContext, PaymentInstrument &paymentInstrument) override {
        if (paymentInstrument.getType() == PaymentInstrumentType::UPI) {
            return (userContext.isUpiEnabled());
        }

        return true;
    }
};

class RecommendationService {
    std::vector<std::unique_ptr<PaymentRule>> paymentRules;

    std::vector<PaymentInstrument> filterPaymentInstruments(Cart& cart, UserContext& userContext) const {
        auto allPaymentInstruments = userContext.getPaymentInstruments();
        std::vector<PaymentInstrument> filteredPaymentInstruments;

        for (auto& paymentInstrument : allPaymentInstruments) {
            bool isValid = true;
            for (const auto& paymentRule : paymentRules) {
                if (not paymentRule->isApplicable(cart, userContext, paymentInstrument)) {
                    isValid = false;
                    break;
                }
            }

            if (isValid) {
                filteredPaymentInstruments.emplace_back(paymentInstrument);
            }
        }

        return filteredPaymentInstruments;
    }

    static void sortPaymentInstrumentsByRelevance(std::vector<PaymentInstrument> paymentInstruments) {
        std::ranges::sort(paymentInstruments,
                          [](const PaymentInstrument& lhs, const PaymentInstrument& rhs) {
                              return lhs.getRelevanceScore() > rhs.getRelevanceScore();
                          });
    }

public:
    RecommendationService() {
        paymentRules.emplace_back(std::make_unique<RegulatoryRule>());
        paymentRules.emplace_back(std::make_unique<TransactionLimitRule>());
        paymentRules.emplace_back(std::make_unique<DeviceRule>());
    }

    std::vector<PaymentInstrument> recommendPaymentInstruments(Cart& cart, UserContext& userContext) const {
        auto filteredPaymentInstruments = filterPaymentInstruments(cart, userContext);
        sortPaymentInstrumentsByRelevance(filteredPaymentInstruments);

        return filteredPaymentInstruments;
    }
};

int PaymentInstrument::id = 0;
int Cart::id = 0;
int Product::id = 0;

// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.
int main() {
    // TIP Press <shortcut actionId="RenameElement"/> when your caret is at the <b>lang</b> variable name to see how CLion can help you rename it.
    Cart cart1, cart2;

    Product p11 {ProductType::CREDIT_CARD_BILL, 10000};
    Product p12 {ProductType::ECOMMERCE, 100000};
    Product p13 {ProductType::OTHER_BILL, 10000};

    Product p21 {ProductType::ECOMMERCE, 10000000};

    cart1.addProduct(p11);
    cart1.addProduct(p12);
    cart1.addProduct(p13);

    cart2.addProduct(p21);

    PaymentInstrument p1 {PaymentInstrumentType::CREDIT_CARD, "ABC", 10000, 90};
    PaymentInstrument p2 {PaymentInstrumentType::UPI, "ABC", 100000, 50};

    UserContext u1 {0, true, {p1, p2}};

    RecommendationService rs;

    std::cout << "Payment recommendations for Cart1\n";
    for (auto recommendation = rs.recommendPaymentInstruments(cart1, u1);
        auto& r : recommendation) {
        r.print();
    }

    std::cout << "Payment recommendations for Cart2\n";
    for (auto recommendation = rs.recommendPaymentInstruments(cart2, u1);
        auto& r : recommendation) {
        r.print();
        }

    return 0;
    // TIP See CLion help at <a href="https://www.jetbrains.com/help/clion/">jetbrains.com/help/clion/</a>. Also, you can try interactive lessons for CLion by selecting 'Help | Learn IDE Features' from the main menu.
}