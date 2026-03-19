#include <iostream>
#include <memory>
#include <string>

class VehicleController; // state class'ında kullanılacağı için şimdi tanımladık. ilerde açıklayacağız.

class State
{ // belirttiğimiz 4 durumun içinde bulunacak fonksiyonlar. ana iskeletimiz.
public:
    virtual ~State() = default;                              // virtual --> bu sınıftan bağımsız diğer sınıflarda kullanılmasını sağlar. ~State ---> destructor.
    virtual void onEntry(VehicleController &controller) = 0; // VehicleController sınıfını referans alan bir controller nesnesi. = 0 demek şuan tanımlama yapmıyorum ilerde yapacağım (her durum için ayrı).
    virtual void execute(VehicleController &controller) = 0;
    virtual void onExit(VehicleController &controller) = 0;
    virtual std::string getName() const = 0; // std::string ---> string dönecek. bulunduğumuz durumun adını döndüreceğiz. böylece hata durumunda debug yaparken sorunun hangi kısımda olacağını kolaylıkla bulacağız.
};

class VehicleController
{
private:
    std::unique_ptr<State> currentState; // aracın bulunduğu mevcut durum.

public:
    bool isBrakePressed = false;   // frene basılı mı?
    bool hvButtonSignal = false;   // HV butonu
    bool rtdButtonSignal = false;  // RTD butonu
    bool hasCriticalError = false; // kritik hata var mı?

    void setState(std::unique_ptr<State> newState)
    { // yeni durum VehicleController'a geçeceği için unique_ptr kullandık.
        if (currentState)
        { // eğer hazırda bir durumdaysak oradan düzgünce çıkmamızı sağlar.
            std::cout << "[TRANSITION]" << currentState->getName() << "durumundan cikiliyor...\n";
            currentState->onExit(*this); // ayrıldığımız durumun temizlik fonksiyonu.
        }
        currentState = std::move(newState); // std::move --> yeni gelen durumu kopyalama, direkt olduğu gibi currentState değişkenine taşı demek. bu satır çalıştığı anda eski durum nesnesi silinir.
        std::cout << "[TRANSITION]" << currentState->getName() << "durumuna girildi.\n";
        currentState->onEntry(*this); //*this --> bu sınıftaki verilerin kontrol edilmesini sağlar.
    }

    void update() // aracın hangi durumda olduğunu güncel olarak görmek için kullanıyoruz.
    {
        if (currentState)
        {
            currentState->execute(*this); // o an hangi durumdaysak, o durumun içindeki kontrollerin yapılmasını sağlar.
        }
    }

    std::string getCurrentStateName() const
    {
        return currentState ? currentState->getName() : "NONE";
    }
};

class FaultState : public State // FaultState adında bir sınıf. State sınıfındaki her şeyi miras alıyor.
{
public:
    void onEntry(VehicleController &c) override // VehicleController'dan bir referans alacağım ve onun metodlarını burada yazacağım.(override)
    {
        std::cout << "!!! [EMERGENCY] FAULT: HV kontaktorleri acildi, tork kesildi!!!\n";
    }

    void execute(VehicleController &c) override {} // sürücünün manuel olarak resetlemesi için burada kalır.

    void onExit(VehicleController &c) override {}

    std::string getName() const override { return "FAULT"; }
};

class RTDState : public State
{
public:
    void onEntry(VehicleController &c) override
    {
        std::cout << "[AUDIO] Buzzer 3 saniye calisiyor... SURUSE HAZIR!\n";
    }

    void execute(VehicleController &c) override
    {
        if (c.hasCriticalError)
        {
            c.setState(std::make_unique<FaultState>());
            return;
        }
    }

    void onExit(VehicleController &c) override {}
    std::string getName() const override { return "RTD"; }
};

class HVEnabledState : public State
{
public:
    void onEntry(VehicleController &c) override
    {
        std::cout << "[SYSTEM] HV Devrede. Pre-charge tamamlandi. RTD onayi bekleniyor..\n";
    }

    void execute(VehicleController &c) override
    {
        if (c.hasCriticalError)
        {
            c.setState(std::make_unique<FaultState>());
            return;
        }

        if (c.isBrakePressed && c.rtdButtonSignal)
        {
            c.setState(std::make_unique<RTDState>());
        }
    }

    void onExit(VehicleController &c) override {}

    std::string getName() const override { return "HV_ENABLED"; }
};

class LVReadyState : public State
{
public:
    void onEntry(VehicleController &c) override
    {
        std::cout << "[SYSTEM] LV Sistemleri AKTIF. Sensorler taraniyor.\n";
    }

    void execute(VehicleController &c) override
    {
        if (c.hasCriticalError)
        {
            c.setState(std::make_unique<FaultState>());
            return;
        }

        if (c.hvButtonSignal)
        {
            c.setState(std::make_unique<HVEnabledState>());
        }
    }

    void onExit(VehicleController &c) override {}
    std::string getName() const override { return "LV_READY"; }
};
