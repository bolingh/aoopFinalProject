#pragma once
#include "DataStrucs.h"
#include "GenerateRand.h"
#include <cstdlib>

class IBrain {
public:
    virtual ~IBrain() = default;
    virtual Action decide(const Perception& p) = 0;
};

class RuleBasedBrain : public IBrain {
private:
    vecc wander_dir;
    int wander_time;
public:
    Action decide(const Perception& p) override {
        Action act;
        if(p.has_predator) { // has predator
            act.forward = p.predator_dir * (-1.0);
            act.speed = 1.0;
            return act;
        }
        else if(p.has_food) { // has food
            act.forward = p.food_dir;
            act.speed = 0.9;
            return act;
        }

        /* move freely
        act.forward = {get_rand(-1.0, 1.0), get_rand(-1.0, 1.0)};
        return act;
        */

        // wandering
        --wander_time;
        if (wander_time <= 0) {
            double rx = get_rand(-1.0, 1.0);
            double ry = get_rand(-1.0, 1.0);
            wander_dir = vecc{rx, ry}.normalized();
            wander_time = get_rand_int(40, 100);
        }
        act.forward = wander_dir;
        act.speed = 0.4;
        return act;
    }
};

class AgileBrain : public IBrain {
private:
    vecc wander_dir;
    int wander_time;
    int juke_direction = -1 + get_rand_int(0, 1) * 2; // -1 or 1
public:
    Action decide(const Perception& p) override {
        Action act;
        if(p.has_predator) { // has predator
            act.speed = 1.0;
            if(p.predator_dis > 60.0) { // predator is far away
                act.forward = p.predator_dir * (-1.0);
            }
            else {
                vecc perp_dir{-p.predator_dir.y, p.predator_dir.x};
                act.forward = p.predator_dir * (-0.3) + perp_dir * (1.0 * juke_direction);
            }
            return act;
        }
        else if(p.has_food) { // has food
            act.forward = p.food_dir;
            act.speed = 0.9;
            return act;
        }

        /* move freely
        act.forward = {get_rand(-1.0, 1.0), get_rand(-1.0, 1.0)};
        return act;
        */

        // wandering
        --wander_time;
        if (wander_time <= 0) {
            double rx = get_rand(-1.0, 1.0);
            double ry = get_rand(-1.0, 1.0);
            wander_dir = vecc{rx, ry}.normalized();
            wander_time = get_rand_int(40, 100);
        }
        act.forward = wander_dir;
        act.speed = 0.4;
        return act;
    }
};

class AgileBrain : public IBrain {
private:
    vecc wander_dir;
    int wander_time;
    int juke_direction = -1 + get_rand_int(0, 1) * 2; // -1 or 1
public:
    Action decide(const Perception& p) override {
        Action act;
        if(p.has_predator) { // has predator
            act.speed = 1.0;
            if(p.predator_dis > 60.0) { // predator is far away
                act.forward = p.predator_dir * (-1.0);
            }
            else {
                vecc perp_dir{-p.predator_dir.y, p.predator_dir.x};
                act.forward = p.predator_dir * (-0.3) + perp_dir * (1.0 * juke_direction);
            }
            return act;
        }
        else if(p.has_food) { // has food
            act.forward = p.food_dir;
            act.speed = 0.9;
            return act;
        }

        /* move freely
        act.forward = {get_rand(-1.0, 1.0), get_rand(-1.0, 1.0)};
        return act;
        */

        // wandering
        --wander_time;
        if (wander_time <= 0) {
            double rx = get_rand(-1.0, 1.0);
            double ry = get_rand(-1.0, 1.0);
            wander_dir = vecc{rx, ry}.normalized();
            wander_time = get_rand_int(40, 100);
        }
        act.forward = wander_dir;
        act.speed = 0.4;
        return act;
    }
};

class AgileBrain : public IBrain {
public:
    Action decide(const Perception& p) override {
        
    }
}

class RandomBrain : public IBrain {
public:
    Action decide(const Perception& p) override {
        double rx = get_rand(), ry = get_rand();
        Vector2 random_dir{rx, ry};
        return Action{random_dir.normalized(), 1.0};
    }
};
