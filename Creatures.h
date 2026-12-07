#pragma once
const int plant_type = 0;
class Plant {
public:
    vecc pos;
    double size, ener;
    bool is_eaten;
};

struct Genome {
    double max_speed, fov, size, agility;
    Genome mutate() const {
        Genome ch = *this;
        if(get_rand(0.0, 1.0) < mutation_rate) {
            ch.max_speed += get_rand(-0.1, 0.1);
            ch.max_speed = max(0.1, ch.max_speed);
            ch.fov += get_rand(-5.0, 5.0);
            ch.fov = max(0.1, ch.fov);
            ch.size += get_rand(-0.5, 0.5);
            ch.size = max(ch.size, 0.1);
            ch.agility += get_rand(-0.1, 0.1);
            ch.agility = max(ch.agility, 0.5);
        }
        return ch;
    }
};

class Organism;
class Sheep;
class Wolf;
class Bear;

unique_ptr<Organism> create_organism(int type, vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b);

struct WorldContext {
    const vector<unique_ptr<Organism>> &orgs;
    const vector<Plant> &plants;
    int world_width, world_height;
};

class Organism {
public:
    Organism(vecc p, vecc v, double e, int t, Genome g, unique_ptr<IBrain> b)
        : pos(p), velo(v), ener(e), type(t), gen(g), brain(move(b)) {}
    virtual ~Organism() = default;
    vecc pos, velo;
    double ener;
    int type; // 1: sheep, 2: wolf, 3: bear
    Genome gen;
    unique_ptr<IBrain> brain;
    int generation = 1;
    
    double get_size() {return gen.size;}
    void decay_energy() {
        double cost = init_decay[type] * (0.5 + 0.5 * velo.len() / init_speed[type]);
        ener = max(0.0, ener - cost);
    }
    virtual Perception sense(const WorldContext &ctx) = 0;
    void act(Action act) {
        double cur_speed = act.speed;
        double ener_ratio = clamp(ener / init_ener[type], 0.0, 1.0);
        cur_speed *= (0.3 + 0.7 + ener_ratio);
        vecc des_dir = act.forward.normalized() * cur_speed;
        if(des_dir.x != 0 || des_dir.y != 0) {
            vecc des_velo = des_dir * gen.max_speed;
            velo = velo * (1.0 - gen.agility) + des_velo * gen.agility; // to move smoother
            if(velo.len() > gen.max_speed) velo = velo.normalized() * gen.max_speed;
        }
        pos = pos + velo;
        double r = gen.size;
        if(pos.x - r < 0) { // left
            pos.x = r;
            velo.x = -velo.x;
        }
        else if(pos.x + r > init_world_width) { // right
            pos.x = init_world_width - r;
            velo.x = -velo.x;
        }
        if(pos.y - r < 0) { // ceil
            pos.y = r;
            velo.y = -velo.y;
        }
        else if(pos.y + r > init_world_height) { // floor
            pos.y = init_world_height - r;
            velo.y = -velo.y;
        }
    }
    unique_ptr<Organism> reproduce() {
        if(ener < init_repro[type]) return nullptr;
        double ch_ener = ener * 0.3;
        ener -= ch_ener;
        vecc ch_pos = pos + vecc{get_rand(-5.0, 5.0), get_rand(-5.0, 5.0)};
        Genome ch_gen = gen.mutate();
        auto ch_brain = make_unique<RuleBasedBrain>();
        auto child = create_organism(
            type,
            ch_pos,
            velo,
            ch_ener,
            ch_gen,
            move(ch_brain)
        );
        child->generation = this->generation + 1;
        return child;
    }
    void tick(const WorldContext& ctx) {
        // decay_energy() -> sense() -> decide() -> act() -> reproduce()
        decay_energy();
        Perception p = sense(ctx);
        Action action = brain->decide(p);
        act(action);
    }
    bool is_dead() {return ener <= 0;}
};

class Sheep : public Organism {
public:
    Sheep(vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) 
        : Organism(p, v, e, 1, g, move(b)) {}
    Perception sense(const WorldContext &ctx) {
        Perception p;
        p.has_food = p.has_predator = false;
        p.food_dir = p.predator_dir = {0, 0};
        double min_food_dist = gen.fov, min_predator_dist = gen.fov;
        for(auto &plant : ctx.plants) {
            if(plant.is_eaten) continue;
            vecc diff = plant.pos - this->pos;
            double dist = diff.len();
            if(dist < min_food_dist) {
                min_food_dist = dist;
                p.has_food = true;
                p.food_dir = diff.normalized();
                p.food_dis = min_food_dist;
            }
        }
        for(auto &other : ctx.orgs) {
            if(other->type > this->type) {
                vecc diff = other->pos - this->pos;
                double dist = diff.len();
                if (dist < min_predator_dist) {
                    min_predator_dist = dist;
                    p.has_predator = true;
                    p.predator_dir = diff.normalized();
                    p.predator_dis = min_predator_dist;
                }
            }
        }
        return p;
    }
};

class Wolf : public Organism {
public:
    Wolf(vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) 
        : Organism(p, v, e, 2, g, move(b)) {}
    Perception sense(const WorldContext& ctx) override {
        Perception p;
        p.has_food = p.has_predator = false;
        p.food_dir = p.predator_dir = {0, 0};
        double min_food_dist = gen.fov, min_predator_dist = gen.fov;
        for(auto &other : ctx.orgs) {
            if(other->type < this->type) { // other->type = 1
                vecc diff = other->pos - this->pos;
                double dist = diff.len();
                if (dist < min_food_dist) {
                    min_food_dist = dist;
                    p.has_food = true;
                    p.food_dir = diff.normalized();
                    p.food_dis = min_food_dist;
                }
            }
            else if(other->type > this->type) { // other->type = 3
                vecc diff = other->pos - this->pos;
                double dist = diff.len();
                if (dist < min_predator_dist) {
                    min_predator_dist = dist;
                    p.has_predator = true;
                    p.predator_dir = diff.normalized();
                    p.predator_dis = min_predator_dist;
                }
            }
        }
        return p;
    }
};

class Bear : public Organism {
public:
    Bear(vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) 
        : Organism(p, v, e, 3, g, move(b)) {}
    Perception sense(const WorldContext& ctx) override {
        Perception p;
        p.has_food = p.has_predator = false;
        p.food_dir = {0, 0};
        double min_food_dist = gen.fov;
        for(auto &other : ctx.orgs) {
            if(other->type < this->type) { // other->type = 1, 2
                vecc diff = other->pos - this->pos;
                double dist = diff.len();
                if (dist < min_food_dist) {
                    min_food_dist = dist;
                    p.has_food = true;
                    p.food_dir = diff.normalized();
                    p.food_dis = min_food_dist;
                }
            }
        }
        return p;
    }
};

unique_ptr<Organism> create_organism(
    int type, vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) {
        using OrganismConstructor = unique_ptr<Organism>(*)(vecc, vecc, double, Genome, unique_ptr<IBrain>);
        static const unordered_map<int, OrganismConstructor> constructors = {
            {1, [](vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) -> unique_ptr<Organism> {
                return make_unique<Sheep>(p, v, e, g, move(b));
            }},
            {2, [](vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) -> unique_ptr<Organism> {
                return make_unique<Wolf>(p, v, e, g, move(b));
            }},
            {3, [](vecc p, vecc v, double e, Genome g, unique_ptr<IBrain> b) -> unique_ptr<Organism> {
                return make_unique<Bear>(p, v, e, g, move(b));
            }}
        };
        return constructors.at(type)(p, v, e, g, move(b));
}