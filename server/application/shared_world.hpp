#pragma once
#include "world_image.hpp"
#include "causal_schedule.hpp"
#include "stations.hpp"
#include "river_workshop.hpp"
#include "river_mill.hpp"
#include "size_comparison.hpp"
#include "authored_scene.hpp"
#include "material_scene.hpp"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <thread>

namespace clearing {
namespace shared {
using Id=std::uint64_t;
using Image=std::shared_ptr<const WorldImage>;
inline constexpr unsigned capacity=16,backlog=64;
inline constexpr unsigned protocol=9,saveVersion=1,stationSaveVersion=2,workshopSaveVersion=3,
                          millSaveVersion=4,objectSaveVersion=5,materialSaveVersion=6,recipe=0x52563131;
enum class Action : unsigned {
    plot,oak,water,vista,cut,restore,chop,shake,pour,recover,save,load,pause,step,turn,
    suspend,resume,visit,operate,
    workshop,bench,leftPier,rightPier,cistern,gather,timber,stone,process,ignite,door,damper,sash,dose,valve,cup,decant,
    comparison,inspectSize,mill,millNext,gate,brake,loadMill,clutch,collect,deliver,advanceMill,
    objects,cutObject,dropObject,reclaimObject,depositObject,previewMills,previewObjects
};
enum class Verdict : unsigned {
    accepted,stale,duplicate,invalid,unavailable,conflict,denied,limited,failed
};
const char *name(Action);
const char *name(Verdict);
struct Look {
    Id generation{},visit{},serial{};
    double yaw{},pitch{};
    int ahead{},right{},up{};
    bool fast{};
};
struct Command {
    Id generation{},visit{},sequence{};
    Action action{};
    double yaw{},pitch{};
    Terrain::Cell cell{};
    Id target{};
    unsigned phase{};
    // An embedded Studio request only. No wire representation.
    std::shared_ptr<const std::vector<RiverMill::Definition>> draft{};
    std::shared_ptr<const MaterialScene::Plan> placements{};
};
struct Receipt {
    Id generation{},sequence{};
    Action action{};
    Verdict result{};
};
struct Player { Id id{},visit{}; Walker pose; };
struct Proof {
    Id generation{},serial{},revision{};
    bool operator==(const Proof &) const=default;
};
struct Frame {
    Proof stamp;
    Id tick{},physical{},debt{};
    unsigned population{};
    Player self;
    bool admin{};
    std::shared_ptr<const std::vector<Player>> nearby;
    Image image;
    LocalFields fields;
    bool regional=true;
    int station=-1;
    Measurement sample;
    Readings readings;
    WorkshopView workshop;
    std::optional<MaterialScene::View> objects;
    RiverMill::View mill;
    // Only the nearest mill can receive controls. Other sites within
    // the projection radius still have visible, collidable geometry.
    std::vector<RiverMill::View> otherMills;
    unsigned millCount{},millIndex{},millRevision{};
    bool millVisible{},carryingWater{},waterWaiting{},authoring{};
};
struct Delivery {
    std::shared_ptr<const Frame> frame;
    std::vector<Receipt> receipts;
};
struct Inputs {
    std::optional<Look> look;
    std::deque<Command> commands;
    Proof confirmed;
};

// Typed mailboxes on either side of the transport. One consumer per lane.
// Poses replace poses. Outcomes remain queued until that consumer takes them.
using Notification=std::function<void()>;
class Channel {
    const Notification inputReady,frameReady;
    mutable std::mutex mutex;
    Inputs pending;
    Delivery latest;
    std::string reason;
public:
    explicit Channel(Notification inputs={},Notification frames={})
        :inputReady(std::move(inputs)),frameReady(std::move(frames)){}
    std::atomic<bool> closed{};
    std::atomic<Id> replaced{};
    void close(std::string message="Disconnected");
    std::string error() const;
    bool send(Command);
    void steer(Look);
    void confirm(Proof);
    Inputs drain(unsigned count=backlog);
    void deliver(std::shared_ptr<const Frame>,std::span<const Receipt>);
    Delivery take();
};
using Link=std::shared_ptr<Channel>;
struct Options {
    unsigned seed=3701;
    std::filesystem::path file;
    bool resume{},sharedPlans=true;
    unsigned publicationHz=20;
    bool regional=true; // full-image observer benchmark control
    bool laboratories=true;
    bool studio{},initialMills=true;
};
struct Metrics {
    Id ticks{},physical{},captures{},frames{},plans{},projections{},commands{},accepted{},rejected{};
    Id debt{},peakDebt{},late{},coalesced{},peakCommands{},confirmed{},reloadNs{};
    unsigned population{};
    double stepUs{},captureUs{},maxUs{};
    Id waterCopies{},waterDeferred{};
    double readUs{},recordsUs{},terrainUs{},standUs{},ownersUs{},prepareUs{};
};
class Authority {
    struct Seat {
        Id id{},visit=1,lastCommand{},lastLook{},expiry{};
        Link link;
        unsigned station{};
        int lab=-1;
        Vec labOrigin{};
        Walker pose;
        struct Departure { Walker pose; int lab; };
        std::optional<Departure> departure;
        Look intent;
        bool admin{};
        Proof proof;
        std::vector<Receipt> receipts;
    };
    Options options;
    bool historicalEnvelope{}; // v1/v2 round trips and dedicated v3 workshop control
    std::unique_ptr<Terrain> land;
    std::unique_ptr<RiverWorkshop> workshop;
    std::unique_ptr<MaterialScene> materials;
    struct Mill {
        RiverMill owner;
        unsigned revision{};
        bool flask{};
        Id carrier{}; // a lease on the flask, never another volume
    };
    std::vector<Mill> mills;
    unsigned closest(Vec) const;
    bool blocked(Vec,Vec) const;
    Verdict hydraulics(Seat &,const Command &);
    Verdict editObject(Seat &,const Command &);
    void preview(Seat &,std::span<const RiverMill::Definition>,unsigned);
    std::unique_ptr<Laboratory> labs=std::make_unique<Laboratory>();
    std::vector<Seat> seats;
    Id generation=1,revision=1,serial{},nextId=1;
    Metrics counters;
    Image source;
    LocalFields fields;
    WorldImage::Settled settled;
    bool structure=true,wet=true,leaves=true,detailDue{};
    void retireClosed();
    void travel(Seat &,Action,int lab=-1);
    Verdict execute(Seat &,const Command &);
    void simulate();
    void load();
public:
    explicit Authority(Options);
    Authority(const Authority &)=delete;
    bool join(Link,bool admin=false);
    void tick();
    void publish();
    bool urgent() const;
    void timing(const spatial::CausalSchedule::Stats &);
    void save() const;
    Metrics metrics() const {return counters;}
    const Terrain &world() const {return *land;}
    const RiverWorkshop &installation() const {return *workshop;}
    Id epoch() const {return generation;}
};

// A single owner loop shared by direct play and the headless listener.
class Host {
    Options options;
    mutable std::mutex mutex;
    std::condition_variable signal;
    std::vector<std::pair<Link,bool>> admissions;
    Metrics last;
    std::string fault;
    bool stopping{};
    std::thread thread;
    void run();
public:
    explicit Host(Options);
    ~Host();
    Link open(bool admin=false,Notification frames={});
    Metrics metrics() const;
    unsigned seed() const {return options.seed;}
    std::string error() const;
};

// The presentation copy never advances physics.
class Client {
    Link link;
    Id sequence{},lookSequence{};
    bool submit(Command);
public:
    std::shared_ptr<const Frame> frame;
    std::optional<Receipt> result;
    explicit Client(Link pipe):link(std::move(pipe)){}
    bool apply(Terrain &,Walker &);
    void move(const Walker &,int ahead,int right,int up,bool fast);
    bool act(Action,Terrain &,const Walker &);
    bool inspectSize(unsigned choice,const Walker &);
    bool previewMills(std::vector<RiverMill::Definition>,unsigned selectedIndex,const Walker &);
    bool previewObjects(MaterialScene::Plan,unsigned selected,const Walker &);
    bool objects(unsigned index,const Walker &);
    bool visit(unsigned index,Terrain &,const Walker &);
    bool operate(int key,Terrain &,const Walker &);
    const Link &channel() const {return link;}
};
void populate(Terrain &,unsigned seed);
} // namespace shared
} // namespace clearing
