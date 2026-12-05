#include "splashkit.h"

// CONSTANTS

const int NUM_FLOORS = 10;
const int NUM_ELEVATORS = 3;
const int MAX_REQUESTS = 10;
const int FLOOR_TOP_Y = 340;
const int FLOOR_GAP = 32;
const double ELEVATOR_SPEED = 1.0;

const int CALL_BUTTON_X = 335;
const int TO_BUTTON_X = 385;
const int BUTTON_W = 45;
const int BUTTON_H = 24;

const int SHAFT_X[NUM_ELEVATORS] = {460, 560, 660};
const int CARD_X[NUM_ELEVATORS] = {255, 555, 855};

// ALL THE DATA TYPES
enum elevator_stage
{
    STAGE_IDLE,      // waiting for a request
    STAGE_TO_PICKUP, // travelling to the passenger
    STAGE_CARRYING   // travelling to the passenger's destination
};

struct request
{
    int pickup;      // floor where the passenger waits
    int destination; // floor where the passenger wants to go
};

struct elevator
{
    int number;
    int current_floor;
    int target_floor;
    double y;
    elevator_stage stage;
    request trip;
    int trips_completed;
};

struct simulation
{
    elevator elevators[NUM_ELEVATORS];
    request queue[MAX_REQUESTS];
    int queue_count;
    int pending_pickup; // floor chosen with CALL, waiting for destination (0 = none)
    int completed_requests;
};

// Converts a floor number to its screen y position
int floor_to_y(int floor_number)
{
    return FLOOR_TOP_Y + (NUM_FLOORS - floor_number) * FLOOR_GAP;
}

// Converts a screen y position to the nearest floor number
int y_to_floor(double y)
{
    return NUM_FLOORS - (int)((y - FLOOR_TOP_Y) / FLOOR_GAP + 0.5); // THE INT TO CONVERT THE DOUBLE TO INT
}

// True if the mouse is inside the given rectangle
bool mouse_in_rect(int x, int y, int w, int h)
{
    return (mouse_x() >= x && mouse_x() <= x + w &&
            mouse_y() >= y && mouse_y() <= y + h);
}

// TO GIVE THE COLOR TO THE LIFTS
color car_color(int index)
{
    if (index == 0)
        return rgb_color(34, 211, 238);
    if (index == 1)
        return rgb_color(250, 204, 21);
    return rgb_color(34, 197, 94);
}

// CREATES A NEW ELEVATOR
elevator create_elevator(int number, int start_floor)
{
    elevator e;
    e.number = number;
    e.current_floor = start_floor;
    e.target_floor = start_floor;
    e.y = floor_to_y(start_floor);
    e.stage = STAGE_IDLE;
    e.trip = {0, 0};
    e.trips_completed = 0;
    return e;
}

simulation create_simulation()
{
    simulation sim;
    sim.elevators[0] = create_elevator(1, 3); // 1 - ELEVATOR
    sim.elevators[1] = create_elevator(2, 6); // 2 - ELEVATOR
    sim.elevators[2] = create_elevator(3, 9); // 3 - ELEVATOR
    sim.queue_count = 0;
    sim.pending_pickup = 0;
    sim.completed_requests = 0;
    return sim;
}

// A call is ignored if the floor is already queued, already being
// picked up, or an idle elevator is standing on that floor
bool call_is_duplicate(const simulation &sim, int pickup_floor)
{
    for (int i = 0; i < sim.queue_count; i++)
    // CASE 1: SAME FLOOR
    {
        if (sim.queue[i].pickup == pickup_floor)
            return true;
    }

    for (int i = 0; i < NUM_ELEVATORS; i++)
    {
        // CASE 2: ALREADY IN QUEUE
        const elevator &e = sim.elevators[i];

        if (e.stage == STAGE_TO_PICKUP && e.trip.pickup == pickup_floor)
            return true;
    }

    return false;
}

// if the MAX request is ok then take the request
void add_request(simulation &sim, request new_request)
{
    if (sim.queue_count < MAX_REQUESTS)
    {
        sim.queue[sim.queue_count] = new_request;
        sim.queue_count++;
    }
}

// the loop will remove the first number
void remove_first_request(simulation &sim)
{
    for (int i = 0; i < sim.queue_count - 1; i++)
    {
        sim.queue[i] = sim.queue[i + 1];
    }
    sim.queue_count--;
}

// Returns the index of the closest idle elevator, or -1 if all are busy
int find_nearest_idle_elevator(const simulation &sim, int floor_number)
{
    int best_index = -1;
    int best_distance = NUM_FLOORS + 1; // TO SET HTE VALUE LARGER - FOR THIS IT IS 11

    for (int i = 0; i < NUM_ELEVATORS; i++)
    {
        const elevator &e = sim.elevators[i];

        if (e.stage == STAGE_IDLE)
        {
            int distance = abs(e.current_floor - floor_number);

            // "<" means the lower-numbered elevator wins a tie
            // if all are at same first elevator will win (sad)
            if (distance < best_distance)
            {
                best_distance = distance;
                best_index = i;
            }
        }
    }

    return best_index;
}

// Gives waiting requests to idle elevators.
// Several elevators can work at once.
void assign_requests(simulation &sim)
{
    while (sim.queue_count > 0)
    {
        int index = find_nearest_idle_elevator(sim, sim.queue[0].pickup);

        if (index == -1)
        {
            // every elevator is busy, wait
            break;
        };

        elevator &e = sim.elevators[index];
        e.trip = sim.queue[0];
        e.stage = STAGE_TO_PICKUP;
        e.target_floor = e.trip.pickup;

        remove_first_request(sim);
    }
}

// Step 1: click CALL on the pickup floor.
// Step 2: click TO on the destination floor.
// "from" and "to"
void handle_click(simulation &sim)
{
    if (!mouse_clicked(LEFT_BUTTON))
    {
        return;
    }

    // Check every floor from 1 to 10, because we don't know which
    // floor's button was clicked.
    for (int floor_number = 1; floor_number <= NUM_FLOORS; floor_number++)
    {
        int button_y = floor_to_y(floor_number) - 5;

        // choose the pickup floor)
        if (mouse_in_rect(CALL_BUTTON_X, button_y, BUTTON_W, BUTTON_H))
        {
            // Case 1: this floor is already selected
            if (sim.pending_pickup == floor_number)
            {
                sim.pending_pickup = 0; // click again to cancel
            }
            // Case 2: select this floor as the pickup floor
            // Check:
            //   - the queue is not full, and
            //   - the call is not a duplicate (floor already queued, being
            //     picked up, or an idle elevator is standing there).
            else if (sim.queue_count < MAX_REQUESTS &&
                     !call_is_duplicate(sim, floor_number))
            {
                sim.pending_pickup = floor_number;
            }
        }

        // TO BUTTON
        //  Is the mouse inside the TO button of this floor?
        if (mouse_in_rect(TO_BUTTON_X, button_y, BUTTON_W, BUTTON_H))
        {
            // Only accept it if:
            //   - a pickup floor was already chosen (pending_pickup != 0), and
            //   - the destination is a different floor from the pickup
            if (sim.pending_pickup != 0 && floor_number != sim.pending_pickup)
            {
                // assign_requests() will give it to an idle elevator later.
                add_request(sim, {sim.pending_pickup, floor_number});

                // The passenger is done, so reset the selection to "nothing".
                sim.pending_pickup = 0;
            }
        }
    }
}

// Moves one elevator one step. Returns true when it finishes a trip.
bool update_elevator(elevator &e)
{
    double destination_y = floor_to_y(e.target_floor);

    if (e.y < destination_y)
    {
        e.y += ELEVATOR_SPEED;
    }
    else if (e.y > destination_y)
    {
        e.y -= ELEVATOR_SPEED;
    }
    e.current_floor = y_to_floor(e.y);

    bool arrived = (e.y == destination_y);

    if (arrived && e.stage == STAGE_TO_PICKUP)
    {
        // Passenger gets in, now head to the destination
        e.stage = STAGE_CARRYING;
        e.target_floor = e.trip.destination;
    }
    else if (arrived && e.stage == STAGE_CARRYING)
    {
        e.stage = STAGE_IDLE;
        e.trips_completed++;
        return true;
    }

    return false;
}



void update_simulation(simulation &sim)
{
    for (int i = 0; i < NUM_ELEVATORS; i++)
    {
        if (update_elevator(sim.elevators[i]))
        {
            sim.completed_requests++;
        }
    }
}



void draw_sidebar()
{
    color muted = rgb_color(148, 163, 184);
    color dim = rgb_color(100, 116, 139);
    color line_color = rgb_color(51, 65, 85);

    fill_rectangle(rgb_color(17, 24, 39), 0, 0, 220, 750);

    draw_text("LIFTLOGIC", rgb_color(34, 211, 238), 25, 30);
    draw_text("SMART ELEVATOR SYSTEM", muted, 25, 65);
    draw_line(line_color, 20, 105, 200, 105);

    draw_text("SYSTEM INFORMATION", dim, 25, 130);
    draw_text("Building: " + std::to_string(NUM_FLOORS) + " floors", muted, 25, 165);
    draw_text("Elevators: " + std::to_string(NUM_ELEVATORS), muted, 25, 195);
    draw_text("Mode: Simulation", muted, 25, 225);
    draw_text("Version: 2.0", muted, 25, 255);
    draw_line(line_color, 20, 295, 200, 295);

    draw_text("HOW TO USE", dim, 25, 320);
    draw_text("1. Click CALL (your floor)", muted, 25, 355);
    draw_text("2. Click TO (destination)", muted, 25, 385);
    draw_text("3. Watch the elevators", muted, 25, 415);
}

void draw_header()
{
    draw_text("Elevator Management Dashboard", color_white(), 255, 30);
    draw_text("Monitor building elevators and passenger requests",
              rgb_color(148, 163, 184), 255, 65);
    draw_line(rgb_color(51, 65, 85), 255, 105, 1160, 105);

    fill_circle(rgb_color(34, 197, 94), 1065, 45, 5);
    draw_text("SYSTEM ONLINE", rgb_color(34, 197, 94), 1080, 37);
}

void draw_elevator_card(const elevator &e, int x)
{
    color muted = rgb_color(148, 163, 184);

    fill_rectangle(rgb_color(30, 41, 59), x, 130, 280, 125);
    draw_text("ELEVATOR 0" + std::to_string(e.number), color_white(), x + 20, 145);

    if (e.stage == STAGE_IDLE)
        draw_text("Trips done: " + std::to_string(e.trips_completed), muted, x + 20, 170);
    else
        draw_text("Trip: " + std::to_string(e.trip.pickup) + " -> " +
                      std::to_string(e.trip.destination),
                  muted, x + 20, 170);

    draw_text("Floor: " + std::to_string(e.current_floor),
              rgb_color(34, 211, 238), x + 20, 195);

    if (e.stage == STAGE_IDLE)
        draw_text("Status: IDLE", rgb_color(34, 197, 94), x + 20, 225);
    else if (e.stage == STAGE_TO_PICKUP)
        draw_text("Status: TO PICKUP", rgb_color(250, 204, 21), x + 20, 225);
    else
        draw_text("Status: CARRYING", rgb_color(250, 204, 21), x + 20, 225);
}

void draw_floor_row(const simulation &sim, int floor_number)
{
    int button_y = floor_to_y(floor_number);
    bool selected = (sim.pending_pickup == floor_number);
    bool choosing_destination = (sim.pending_pickup != 0 &&
                                 sim.pending_pickup != floor_number);

    draw_text("Floor " + std::to_string(floor_number),
              rgb_color(148, 163, 184), 275, button_y);

    // CALL button: lit up when it is the chosen pickup floor
    if (selected)
    {
        fill_rectangle(rgb_color(34, 211, 238), CALL_BUTTON_X, button_y - 5, BUTTON_W, BUTTON_H);
        draw_text("CALL", rgb_color(15, 23, 42), CALL_BUTTON_X + 5, button_y);
    }
    else
    {
        fill_rectangle(rgb_color(51, 65, 85), CALL_BUTTON_X, button_y - 5, BUTTON_W, BUTTON_H);
        draw_text("CALL", color_white(), CALL_BUTTON_X + 5, button_y);
    }

    // TO button: only bright while the passenger is choosing a destination
    if (choosing_destination)
    {
        fill_rectangle(rgb_color(250, 204, 21), TO_BUTTON_X, button_y - 5, BUTTON_W, BUTTON_H);
        draw_text("TO", rgb_color(15, 23, 42), TO_BUTTON_X + 13, button_y);
    }
    else
    {
        fill_rectangle(rgb_color(30, 41, 59), TO_BUTTON_X, button_y - 5, BUTTON_W, BUTTON_H);
        draw_text("TO", rgb_color(100, 116, 139), TO_BUTTON_X + 13, button_y);
    }

    draw_line(rgb_color(71, 85, 105), 440, button_y + 12, 800, button_y + 12);
}

void draw_building(const simulation &sim)
{
    fill_rectangle(rgb_color(30, 41, 59), 255, 280, 570, 420);

    draw_text("BUILDING OVERVIEW", color_white(), 275, 295);
    draw_text("Click CALL on your floor, then TO on your destination",
              rgb_color(148, 163, 184), 275, 320);

    for (int floor_number = NUM_FLOORS; floor_number >= 1; floor_number--)
    {
        draw_floor_row(sim, floor_number);
    }

    for (int i = 0; i < NUM_ELEVATORS; i++)
    {
        const elevator &e = sim.elevators[i];

        fill_rectangle(rgb_color(15, 23, 42), SHAFT_X[i], 330, 65, 330);
        fill_rectangle(car_color(i), SHAFT_X[i] + 5, e.y - 8, 55, 24);
        draw_text("0" + std::to_string(e.number), rgb_color(15, 23, 42),
                  SHAFT_X[i] + 23, e.y - 3);
    }
}

void draw_analytics(const simulation &sim)
{
    color muted = rgb_color(148, 163, 184);
    color cyan = rgb_color(34, 211, 238);
    color dim = rgb_color(100, 116, 139);

    fill_rectangle(rgb_color(30, 41, 59), 855, 280, 280, 420);

    draw_text("LIVE ANALYTICS", color_white(), 875, 295);
    draw_text("Current simulation statistics", muted, 875, 320);
    draw_line(rgb_color(71, 85, 105), 875, 345, 1115, 345);

    draw_text("PENDING REQUESTS", muted, 875, 365);
    draw_text(std::to_string(sim.queue_count), cyan, 875, 390);

    draw_text("COMPLETED REQUESTS", muted, 875, 430);
    draw_text(std::to_string(sim.completed_requests), cyan, 875, 455);

    int active_elevators = 0;
    for (int i = 0; i < NUM_ELEVATORS; i++)
    {
        if (sim.elevators[i].stage != STAGE_IDLE)
            active_elevators++;
    }

    draw_text("ACTIVE ELEVATORS", muted, 875, 495);
    draw_text(std::to_string(active_elevators) + " / " + std::to_string(NUM_ELEVATORS), cyan, 875, 520);

    draw_text("PASSENGER INPUT", muted, 875, 560);

    if (sim.pending_pickup != 0)
    {
        draw_text("From floor " + std::to_string(sim.pending_pickup), cyan, 875, 585);
        draw_text("Now click TO a floor", muted, 875, 615);
    }
    else
    {
        draw_text("No active selection", dim, 875, 585);
        draw_text("Click CALL to begin", dim, 875, 615);
    }

    if (sim.queue_count == MAX_REQUESTS)
        draw_text("QUEUE FULL - WAIT", rgb_color(248, 113, 113), 875, 665);
    else
        draw_text("Queue capacity: " + std::to_string(MAX_REQUESTS) + " requests", dim, 875, 665);
}

void draw_all(const simulation &sim)
{
    clear_screen(rgb_color(15, 23, 42));

    draw_sidebar();
    draw_header();

    for (int i = 0; i < NUM_ELEVATORS; i++)
    {
        draw_elevator_card(sim.elevators[i], CARD_X[i]);
    }

    draw_building(sim);
    draw_analytics(sim);
}


//FINALLL HERE ONLY 

int main()
{
    open_window("LiftLogic - Smart Elevator System", 1200, 750);

    simulation sim = create_simulation();

    while (!quit_requested())
    {
        process_events();

        handle_click(sim);
        assign_requests(sim);
        update_simulation(sim);

        draw_all(sim);
        refresh_screen(60);
    }

    return 0;
}




//MADE BY HUMAN,
//GRAPHICAL ENHANCEMENT BY THE AI (COLORS, AND POSITIONING THEME)
//ON EARTH