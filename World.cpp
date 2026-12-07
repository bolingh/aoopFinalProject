#include "headers.h"

//using Brain = RuleBasedBrain;
using Brain = AgileBrain;

class World {
private:
    int width, height;
    vector<unique_ptr<Organism>> orgs;
    vector<Plant> plants;
    vecc rand_pos() {return {get_rand((double)width), get_rand((double)height)};}
    vecc rand_dir() {
        vecc dir(get_rand(-1.0, 1.0), get_rand(-1.0, 1.0));
        return dir.normalized();
    }
    WorldContext to_ctx() {return {orgs, plants, width, height};}
public:
    World() : width(init_world_width), height(init_world_height) {
        plants.resize(plant_max_num);
        for(int i = 0; i < plant_max_num; ++i) {
            auto &plant = plants[i];
            plant.pos = rand_pos();
            plant.size = init_sz[plant_type];
            plant.ener = init_ener[plant_type];
            plant.is_eaten = (i >= init_num[plant_type]);
        }
        for(int t = 1; t <= 3; ++t) {
            for(int i = 0; i < init_num[t]; ++i) {
                vecc p(rand_pos());
                Genome g = {init_speed[t], init_fov[t], init_sz[t], init_agility[t]};
                auto b = make_unique<Brain>();
                orgs.push_back(create_organism(t, p, rand_dir() * init_speed[t], init_ener[t], g, move(b)));
            }
        }
    }
    void step() {
        // for all org:orgs, org->tick() (moves)
        // check eating
        // clean deads, reproduce, spawn plants
        WorldContext ctx = to_ctx();
        for(auto &org : orgs) org->tick(ctx);
        // 1. sheep eat plant
        for(auto &org : orgs) {
            if(org->type == 1 && !org->is_dead()) {
                double r = org->get_size();
                for(auto &plant : plants) {
                    if(plant.is_eaten) continue;
                    vecc diff = plant.pos - org->pos;
                    double dist_sq = diff.x * diff.x + diff.y * diff.y;
                    double hit_dist = r + plant.size;
                    if(dist_sq <= hit_dist * hit_dist) {
                        plant.is_eaten = true;
                        org->ener += plant.ener * 0.8; 
                        break;
                    }
                }
            }
        }
        // 2. wolf eat sheep/bear eat sheep and wolf
        for(auto &predator : orgs) {
            if(predator->is_dead()) continue;
            if(predator->type == 2 || predator->type == 3) {
                double pred_r = predator->get_size();
                for(auto &prey : orgs) {
                    if(prey->is_dead() || predator == prey) continue;
                    bool is_prey = (predator->type == 2 && prey->type == 1) ||
                                (predator->type == 3 && (prey->type == 1 || prey->type == 2));
                    if(is_prey) {
                        vecc diff = prey->pos - predator->pos;
                        double dist_sq = diff.x * diff.x + diff.y * diff.y;
                        double hit_dist = pred_r + prey->get_size();
                        if (dist_sq <= hit_dist * hit_dist) {
                            double gain = max(15.0, prey->ener * 0.8);
                            predator->ener += gain;
                            prey->ener = 0; 
                            break;
                        }
                    }
                }
            }
        }
        // reproduce
        vector<unique_ptr<Organism>> babies;
        for(auto &org : orgs) {
            if(!org->is_dead()) {
                auto baby = org->reproduce();
                if(baby) babies.push_back(move(baby));
            }
        }
        for(auto &b : babies) orgs.push_back(move(b));
        erase_if(orgs, [](const unique_ptr<Organism> &org) {
            return org->is_dead();
        });
        // plant respawn
        int plant_spawn = 1;
        for(auto &plant : plants) {
            if(plant.is_eaten && plant_spawn > 0) {
                --plant_spawn;
                plant.pos = rand_pos();
                plant.is_eaten = false;
            }
        }
    }
    int get_width() {return width;}
    int get_height() {return height;}
    vector<RenderEntity> get_render_entities() {
        vector<RenderEntity> entities;
        for(auto &org : orgs)
            entities.push_back({org->pos.x, org->pos.y, org->gen.size, org->type});
        for(auto &plant : plants)
            entities.push_back({plant.pos.x, plant.pos.y, plant.size, plant_type});
        return entities;
    }
    vector<int> get_counts() {
        vector<int> cnt(4);
        for(auto &plant : plants) {
            if(!plant.is_eaten) ++cnt[plant_type];
        }
        for(auto &org : orgs) {
            if(!org->is_dead()) ++cnt[org->type];
        }
        return cnt;
    }
    map<string, double> get_sheep_stats() {
        map<string, double> stats;
        int max_gen = 1;
        double sum_speed = 0.0;
        int cnt = 0;
        for(auto &org : orgs) {
            if(org->is_dead()) continue;
            max_gen = max(max_gen, org->generation);
            if(org->type == 1) {
                sum_speed += org->gen.max_speed;
                ++cnt;
            }
        }
        stats["max_gen"] = (double)max_gen;
        stats["avg_sheep_speed"] = (cnt > 0) ? (sum_speed / cnt) : 0.0;
        stats["sheep_count"] = (double)cnt;
        return stats;
    }
};

/*
int main() {
    for(int i = 1; i <= 10; ++i) {
        for(int j = 0; j < 3; ++j) cout << get_rand(0, i) << ' ';
        cout << '\n';
    }
}
*/

// pybind11
PYBIND11_MODULE(World, m) {
    pybind11::class_<RenderEntity>(m, "RenderEntity")
        .def_readonly("x", &RenderEntity::x)
        .def_readonly("y", &RenderEntity::y)
        .def_readonly("radius", &RenderEntity::size)
        .def_readonly("type", &RenderEntity::type);

    pybind11::class_<World>(m, "World")
        .def(pybind11::init<>())
        .def("step", &World::step)
        .def("get_width", &World::get_width)
        .def("get_height", &World::get_height)
        .def("get_render_entities", &World::get_render_entities)
        .def("get_counts", &World::get_counts)
        .def("get_sheep_stats", &World::get_sheep_stats);
}