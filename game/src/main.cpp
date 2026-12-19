#include "ea1.cpp"

enum AppState
{
    APP_STATE_BALL_PIT,
    APP_STATE_COLLIDER_TEST,
    APP_STATE_FORCES,
    APP_STATE_ANGRYBIRDS
};

struct BallPit
{
    std::vector<Entity> entities;
    // TODO -- test plane in isolation, then integrate into ball pit
};

struct ColliderTest
{
    std::array<Collider, 4> templates;

    Entity a;
    Entity b;
};

struct Forces
{
    std::vector<Entity> entities;
};

struct AngryBirds
{
    std::vector<Entity> entities;
    std::vector<Entity> birds;
	std::vector<Entity> pigs;
	std::vector<Entity> blocks;
	std::vector<Entity> ground;
};

void AppInitBallPit(BallPit* ball_pit);
void AppInitColliderTest(ColliderTest* collider_test);
void AppInitForces(Forces* forces);
void AppInitAngryBirds(AngryBirds* angrybirds);

void AppUpdateColliderTest(ColliderTest* collider_test);
void AppUpdateBallPit(BallPit* ball_pit);
void AppUpdateForces(Forces* forces);
void AppUpdateAngryBirds(AngryBirds* angrybirds);

void AppDrawColliderTest(ColliderTest& collider_test);
void AppDrawBallPit(const BallPit& ball_pit);
void AppDrawForces(const Forces& forces);
void AppDrawAngryBirds(const AngryBirds& angrybirds);


void AppReset(int state, ColliderTest* collider_test, BallPit* ball_pit, Forces* forces, AngryBirds* angrybirds);

Entity CreateBall();

void OnCollisionBall(Entity* self, Entity* other)
{
    Color color = BLANK;
    color.r = GetRandomValue(0, 255);
    color.g = GetRandomValue(0, 255);
    color.b = GetRandomValue(0, 255);
    color.a = 255;
    self->color = color;
    self->collision = true;
    self->collision_count++;

    if (self->collision_count >= 3)
    {
        self->destroy = true;
    }
}

void OnDestroyBall(Entity& self, std::vector<Entity>& entities)
{
    entities.push_back(CreateBall());
}

int main()
{
    InitWindow(1200, 800, "Angry Birds");
    InitAudioDevice();
    SetTargetFPS(60);

    int state = APP_STATE_ANGRYBIRDS;
    BallPit ball_pit{};
    ColliderTest collider_test{};
    Forces forces{};
    AngryBirds angrybirds{};
    AppReset(state, &collider_test, &ball_pit, &forces, &angrybirds);

    int frame_count = 0;
    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_TAB))
        {
            ++state %= 4;
            AppReset(state, &collider_test, &ball_pit, &forces, &angrybirds);
        }

        if (IsKeyPressed(KEY_R))
        {
            AppReset(state, &collider_test, &ball_pit, &forces, &angrybirds);
        }

        // Don't apply motion until GetFrameTime() is stable
        if (frame_count >= 2)
        {
            switch (state)
            {
            case APP_STATE_BALL_PIT:
                AppUpdateBallPit(&ball_pit);
                break;
            case APP_STATE_COLLIDER_TEST:
                AppUpdateColliderTest(&collider_test);
                break;
            case APP_STATE_FORCES:
                AppUpdateForces(&forces);
                break;
			case APP_STATE_ANGRYBIRDS:
				AppUpdateAngryBirds(&angrybirds);
				break;
            }
        }
        
        BeginDrawing();
        switch (state)
        {
        case APP_STATE_BALL_PIT:
            AppDrawBallPit(ball_pit);
            break;
        case APP_STATE_COLLIDER_TEST:
            AppDrawColliderTest(collider_test);
            break;
        case APP_STATE_FORCES:
            AppDrawForces(forces);
            break;
		case APP_STATE_ANGRYBIRDS:
			AppDrawAngryBirds(angrybirds);
			break;
        }
        EndDrawing();

        frame_count++;
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}

void AppUpdateBallPit(BallPit* ball_pit)
{
    std::vector<Entity>& entities = ball_pit->entities;

    float dt = GetFrameTime();
    static float spawn_timer = 0.0f;
    spawn_timer += dt;


    if (spawn_timer >= 0.5f)
    {
        spawn_timer = 0.0f;
        Entity new_ball = CreateBall();
        entities.push_back(new_ball);
    }

    for (Entity& e : ball_pit->entities)
    {
        e.collision = false;
        EntityUpdate(e, dt);
    }

    std::vector<EntityHit> hits = WorldDetectCollisions(ball_pit->entities);
    WorldResolveCollisions(hits);

    for (size_t i = 0; i < entities.size();)
    {
        if (entities[i].destroy)
        {
            Entity ballToDestroy = entities[i];
            entities[i] = entities.back();
            entities.pop_back();

            if (ballToDestroy.on_destroy != nullptr)
            {
                ballToDestroy.on_destroy(ballToDestroy, entities);
            }
        }
        else
        {
            ++i;
        }
    }
}

Entity CreateBall()
{
    Entity ball{};
    Vector2 dir = Vector2Rotate(Vector2UnitX, GetRandomValue(0, 360) * DEG2RAD);
    ball.pos = { GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };
    ball.pos += dir * 50.0f;
    ball.vel = dir * 150.0f;
    ball.collider.type = COLLIDER_TYPE_CIRCLE;
    ball.collider.circle.radius = 10.0f;
    ball.color.r = GetRandomValue(0, 255);
    ball.color.g = GetRandomValue(0, 255);
    ball.color.b = GetRandomValue(0, 255);
    ball.color.a = 255;
    ball.collision_count = 0;
    ball.mass_inverse = 1.0f;
    ball.gravity_scale = 0.0f;
    ball.coeff_restitution = 1.0f;
    ball.on_collision = OnCollisionBall;
    ball.on_destroy = OnDestroyBall;

    return ball;
}

void AppInitBallPit(BallPit* ball_pit)
{
    ball_pit->entities.clear();

    //{
    //    Entity left;
    //}
    Entity topPlane{};
    topPlane.pos = { 400.0f, 0.0f };
    topPlane.collider.type = COLLIDER_TYPE_PLANE;
    topPlane.collider.plane.normal = { 0.0f, 1.0f };
    topPlane.coeff_restitution = 1.0f;
        

    Entity bottomPlane{};
    bottomPlane.pos = { 400.0f, (float)GetScreenHeight() };
    bottomPlane.collider.type = COLLIDER_TYPE_PLANE;
    bottomPlane.collider.plane.normal = { 0.0f, -1.0f };
    bottomPlane.coeff_restitution = 1.0f;

    Entity leftPlane{};
    leftPlane.pos = { 0.0f, 400.0f };
    leftPlane.collider.type = COLLIDER_TYPE_PLANE;
    leftPlane.collider.plane.normal = { 1.0f, 0.0f };
    leftPlane.coeff_restitution = 1.0f;

    Entity rightPlane{};
    rightPlane.pos = { (float)GetScreenWidth(), 400.0f };
    rightPlane.collider.type = COLLIDER_TYPE_PLANE;
    rightPlane.collider.plane.normal = { -1.0f, 0.0f };
    rightPlane.coeff_restitution = 1.0f;

    ball_pit->entities.push_back(topPlane);
    ball_pit->entities.push_back(bottomPlane);
    ball_pit->entities.push_back(leftPlane);
    ball_pit->entities.push_back(rightPlane);


}

void AppInitColliderTest(ColliderTest* collider_test)
{
    collider_test->templates[COLLIDER_TYPE_CIRCLE].circle.radius = 20.0f;
    collider_test->templates[COLLIDER_TYPE_AABB].aabb.half_extents = { 40.0f, 20.0f };
    collider_test->templates[COLLIDER_TYPE_CAPSULE].capsule.radius = 10.0f;
    collider_test->templates[COLLIDER_TYPE_CAPSULE].capsule.half_length = 80.0f;
    collider_test->templates[COLLIDER_TYPE_CAPSULE].capsule.direction = Vector2Rotate(Vector2UnitX, -30.0f * DEG2RAD);

    collider_test->templates[COLLIDER_TYPE_CIRCLE].type = COLLIDER_TYPE_CIRCLE;
    collider_test->templates[COLLIDER_TYPE_AABB].type = COLLIDER_TYPE_AABB;
    collider_test->templates[COLLIDER_TYPE_CAPSULE].type = COLLIDER_TYPE_CAPSULE;

    Entity& a = collider_test->a;
    Entity& b = collider_test->b;
    a.collider = collider_test->templates[COLLIDER_TYPE_AABB];
    b.collider = collider_test->templates[COLLIDER_TYPE_CAPSULE];
    a.pos = { GetScreenWidth() * 0.25f, GetScreenHeight() * 0.5f };
    b.pos = { GetScreenWidth() * 0.75f, GetScreenHeight() * 0.5f };
}

void AppInitForces(Forces* forces)
{
    forces->entities.clear();

    {
        Entity plane{};
        plane.pos = { 400.0f, 600.0f };
        plane.color = GRAY;

        plane.collider.type = COLLIDER_TYPE_PLANE;
        //plane.collider.plane.normal = Vector2UnitY * -1.0f;
        plane.collider.plane.normal = Vector2Rotate(Vector2UnitX, -60.0f * DEG2RAD);

        forces->entities.push_back(plane);
    }

    {
        Entity light{};
        light.pos = { GetScreenWidth() * 0.25f, GetScreenHeight() * 0.5f };
    
        light.gravity_scale = 1.0f;
        light.mass_inverse = 1.0f / 1.0f;
    
        light.collider.type = COLLIDER_TYPE_CIRCLE;
        light.collider.circle.radius = 20.0f;
    
        forces->entities.push_back(light);
    }

    {
        Entity medium{};
        medium.pos = { GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };

        medium.gravity_scale = 1.0f;
        medium.mass_inverse = 1.0f / 2.0f;

        medium.collider.type = COLLIDER_TYPE_CIRCLE;
        medium.collider.circle.radius = 20.0f;

        forces->entities.push_back(medium);
    }

    {
        Entity heavy{};
        heavy.pos = { GetScreenWidth() * 0.75f, GetScreenHeight() * 0.5f };
    
        heavy.gravity_scale = 1.0f;
        heavy.mass_inverse = 1.0f / 5.0f;
    
        heavy.collider.type = COLLIDER_TYPE_CIRCLE;
        heavy.collider.circle.radius = 20.0f;
    
        forces->entities.push_back(heavy);
    }

    Vector2 launch_force = Vector2UnitY * -10000.0f;
    for (Entity& entity : forces->entities)
        entity.force = launch_force;
}

void AppUpdateColliderTest(ColliderTest* test)
{
    Entity& a = test->a;
    Entity& b = test->b;
    b.pos = GetMousePosition();

    Vector2 mtv = Vector2Zeros;
    CollisionFunc func = COLLISION_TABLE[a.collider.type][b.collider.type];
    bool collision = func(a.pos, a.collider, b.pos, b.collider, &mtv);

    a.pos += mtv;
    a.color = collision ? RED : GREEN;
    b.color = collision ? RED : GREEN;
}

void AppUpdateForces(Forces* forces)
{
    float dt = GetFrameTime();
    for (Entity& e : forces->entities)
    {
        e.collision = false;
        EntityUpdate(e, dt);
    }

    std::vector<EntityHit> hits = WorldDetectCollisions(forces->entities);
    WorldResolveCollisions(hits);
}

void AppDrawBallPit(const BallPit& ball_pit)
{
    ClearBackground(WHITE);
    for (const Entity& ball : ball_pit.entities)
        DrawCollider(ball.pos, ball.collider, ball.color);
    if (!ball_pit.entities.empty())
        DrawText(TextFormat("%i", ball_pit.entities.size()), 10, 10, 20, ball_pit.entities.back().color);
    DrawFPS(720, 5);
}

void AppDrawForces(const Forces& forces)
{
    ClearBackground(WHITE);
    for (const Entity& e : forces.entities)
    {
        DrawCollider(e.pos, e.collider, e.collision ? RED : GREEN);
    }
    //DrawCircleV(forces.light.pos, 20.0f, GREEN);
    //DrawCircleV(forces.medium.pos, 20.0f, GREEN);
    //DrawCircleV(forces.heavy.pos, 20.0f, GREEN);
    //DrawCollider(forces.plane.pos, forces.plane.collider, forces.plane.color);
}

void AppReset(int state, ColliderTest* collider_test, BallPit* ball_pit, Forces* forces, AngryBirds* angrybirds)
{
    if (state == APP_STATE_BALL_PIT)
        AppInitBallPit(ball_pit);
    else if (state == APP_STATE_COLLIDER_TEST)
        AppInitColliderTest(collider_test);
    else if (state == APP_STATE_FORCES)
        AppInitForces(forces);
    else if (state == APP_STATE_ANGRYBIRDS)
        AppInitAngryBirds(angrybirds);
}

void AppDrawColliderTest(ColliderTest& test)
{
    DrawCollider(test.a.pos, test.a.collider, test.a.color);
    DrawCollider(test.b.pos, test.b.collider, test.b.color);

    static int type_a = test.a.collider.type;
    static int type_b = test.b.collider.type;
    ClearBackground(WHITE);
    GuiToggleGroup({ 10, 10, 90, 30 }, "None A;Circle A;Box A;Capsule A", &type_a);
    GuiToggleGroup({ 10, 45, 90, 30 }, "None B;Circle B;Box B;Capsule B", &type_b);
    test.a.collider = test.templates[type_a];
    test.b.collider = test.templates[type_b];
}



void AppInitAngryBirds(AngryBirds* angrybirds)
{
	angrybirds->entities.clear();
	angrybirds->birds.clear();
    angrybirds->pigs.clear();
	angrybirds->blocks.clear();
	angrybirds->ground.clear();

    //Ground AABB
    Entity ground{};
    ground.pos = { GetScreenWidth() / 2.0f, GetScreenHeight() - 20.0f };
    ground.color = GRAY;
    ground.collider.type = COLLIDER_TYPE_AABB;
    ground.collider.aabb.half_extents = { 800.0f, 20.0f };
	ground.coeff_restitution = 0.5f;
	ground.coeff_friction = 0.5f;
    angrybirds->ground.push_back(ground);

    //Walls
	Entity leftWall{};
	leftWall.pos = { 0.0f, GetScreenHeight() / 2.0f };
	leftWall.color = GRAY;
	leftWall.collider.type = COLLIDER_TYPE_PLANE;
	leftWall.collider.plane.normal = { 1.0f, 0.0f };
	angrybirds->ground.push_back(leftWall);
    
	Entity rightWall{};
	rightWall.pos = { (float)GetScreenWidth(), GetScreenHeight() / 2.0f };
	rightWall.color = GRAY;
	rightWall.collider.type = COLLIDER_TYPE_PLANE;
	rightWall.collider.plane.normal = { -1.0f, 0.0f };
	angrybirds->ground.push_back(rightWall);

	Entity topWall{};
	topWall.pos = { GetScreenWidth() / 2.0f, 0.0f };
	topWall.color = GRAY;
	topWall.collider.type = COLLIDER_TYPE_PLANE;
	topWall.collider.plane.normal = { 0.0f, 1.0f };
	angrybirds->ground.push_back(topWall);

    //Tower Blocks
    Entity block1{};
    block1.pos = { 700, GetScreenHeight() - 100.0f };
    angrybirds->blocks.push_back(block1);

    Entity block2{};
    block2.pos = { 700, GetScreenHeight() - 135.0f };
    angrybirds->blocks.push_back(block2);

    Entity block3{};
    block3.pos = { 700, GetScreenHeight() - 170.0f };
    angrybirds->blocks.push_back(block3);

    Entity block4{};
    block1.pos = { 1000, GetScreenHeight() - 100.0f };
    angrybirds->blocks.push_back(block1);

    Entity block5{};
    block2.pos = { 1000, GetScreenHeight() - 135.0f };
    angrybirds->blocks.push_back(block2);

    Entity block6{};
    block3.pos = { 1000, GetScreenHeight() - 170.0f };
    angrybirds->blocks.push_back(block3);


    for (Entity& block : angrybirds->blocks)
    {
        block.color = BROWN;
        block.collider.type = COLLIDER_TYPE_AABB;
        block.collider.aabb.half_extents = {35.0f, 35.0f };
        block.coeff_friction = 0.5f;
        block.coeff_restitution = 0.25f;
        block.mass_inverse = 1 / 2.0f;
        block.gravity_scale = 1.0f;
    }


    //special horizontal large block
    Entity block7{};
    block7.pos = { 850, GetScreenHeight() - 205.0f };
    block7.color = BROWN;
    block7.collider.type = COLLIDER_TYPE_AABB;
    block7.collider.aabb.half_extents = { 185.0f, 30.0f };
    block7.coeff_friction = 0.5f;
    block7.coeff_restitution = 0.25f;
    block7.mass_inverse = 1 / 2.0f;
    block7.gravity_scale = 1.0f;
    angrybirds->blocks.push_back(block7);


    //spawn pigs

    Entity pig1{};
    pig1.pos = { 800, GetScreenHeight() - 50.0f };
    angrybirds->pigs.push_back(pig1);

    Entity pig2{};
    pig2.pos = { 900, GetScreenHeight() - 50.0f };
    angrybirds->pigs.push_back(pig2);

    Entity pig3{};
    pig3.pos = { 850, GetScreenHeight() - 350.0f };
    angrybirds->pigs.push_back(pig3);


    for (Entity& pig : angrybirds->pigs)
    {
        pig.color = GREEN;
        pig.collider.type = COLLIDER_TYPE_CIRCLE;
        pig.collider.circle.radius = 20.0f;
        pig.coeff_friction = 0.5f;
        pig.coeff_restitution = 0.25f;
        pig.mass_inverse = 1 / 2.0f;
        pig.gravity_scale = 1.0f;
    }

}

void AppUpdateAngryBirds(AngryBirds* angrybirds)
{
    float dt = GetFrameTime();
	Vector2 slingshot_pos = { 250.0f, (float)GetScreenHeight() - 250.0f };
    Vector2 mouse_pos = GetMousePosition();
    Vector2 mtv = Vector2Zeros;

    if (angrybirds->birds.empty()) 
    {
        Entity bird{};
		bird.pos = slingshot_pos;
        bird.collider.type = COLLIDER_TYPE_CIRCLE;
        bird.collider.circle.radius = 20.0f;
        bird.color = RED;
        bird.gravity_scale = 0.0f;
        bird.mass_inverse = 1.0f / 2.0f;
        bird.coeff_restitution = 0.5f;
        bird.coeff_friction = 0.5f;
        angrybirds->birds.push_back(bird);
    }
	
    Entity& bird = angrybirds->birds.back();
	if (!bird.launched)
	{
        if (IsMouseButtonDown(0))
        {
            Entity& bird = angrybirds->birds.back();
            bird.pos.x = Clamp(mouse_pos.x, slingshot_pos.x - 200.0f, slingshot_pos.x);
            bird.pos.y = Clamp(mouse_pos.y, slingshot_pos.y - 150.0f, slingshot_pos.y + 150.0f);
            bird.grabbed = true;
        }

        if (IsMouseButtonReleased(0))
        {
            Entity& bird = angrybirds->birds.back();
            Vector2 launch_dir = Vector2Normalize(slingshot_pos - bird.pos);
            Vector2 launch_force = launch_dir * Vector2Length(slingshot_pos - bird.pos) * 5.0f;
            bird.vel = launch_force * bird.mass_inverse;
            bird.gravity_scale = 1.0f;
            bird.coeff_restitution = 0.5f;
            bird.launched = true;
        }
	}

    if (!angrybirds->birds.empty()) 
    {
        if (!bird.grabbed && IsKeyPressed(KEY_SPACE))
        {
            if (bird.collider.type == COLLIDER_TYPE_CIRCLE)
            {
                bird.collider.type = COLLIDER_TYPE_AABB;
                bird.collider.aabb.half_extents = { 20.0f, 20.0f };
                bird.mass_inverse = 1.0f / 3.0f;
                bird.color = BLUE;

            }
            else if (bird.collider.type == COLLIDER_TYPE_AABB)
            {
                bird.collider.type = COLLIDER_TYPE_CIRCLE;
                bird.collider.circle.radius = 20.0f;
                bird.mass_inverse = 1.0f / 2.0f;
                bird.color = RED;
            }
        }
    }


    //COLLISIONS AGAINST GROUND

    for (Entity& g : angrybirds->ground)
    {
        for (Entity& e : angrybirds->birds)
        {
			CollisionFunc func = COLLISION_TABLE[e.collider.type][g.collider.type];
			bool collision = func(e.pos, e.collider, g.pos, g.collider, nullptr);
			if (collision)
			{
				e.collision = true;
				e.destroy = true;
				angrybirds->birds.pop_back();
			}
        }

        for (Entity& b : angrybirds->blocks)
        {
            CollisionFunc func = COLLISION_TABLE[b.collider.type][g.collider.type];
            bool collision = func(b.pos, b.collider, g.pos, g.collider, &mtv);
            if (collision)
            {
                b.pos += mtv;

                Vector2 normal = Vector2Normalize(mtv);
                float into_ground = Vector2DotProduct(b.vel, normal);
                if (into_ground < 0.0f)
                {
                    b.vel -= normal * into_ground;
                }
                
            }
        }

        for (Entity& p : angrybirds->pigs)
        {
            CollisionFunc func = COLLISION_TABLE[p.collider.type][g.collider.type];
            bool collision = func(p.pos, p.collider, g.pos, g.collider, &mtv);
            if (collision)
            {
                p.pos += mtv;

                Vector2 normal = Vector2Normalize(mtv);
                float into_ground = Vector2DotProduct(p.vel, normal);
                if (into_ground < 0.0f)
                {
                    p.vel -= normal * into_ground;
                }

            }
        }
        
    }

    //COLLISIONS AGAINST BLOCKS

    for (Entity& b : angrybirds->blocks)
    {
        for (Entity& e : angrybirds->birds)
        {
            CollisionFunc func = COLLISION_TABLE[e.collider.type][b.collider.type];
            bool collision = func(e.pos, e.collider, b.pos, b.collider, &mtv);
            if (collision)
            {
                e.pos += mtv;
            }
        }

        for (Entity& p : angrybirds->pigs)
        {
            CollisionFunc func = COLLISION_TABLE[p.collider.type][b.collider.type];
            bool collision = func(p.pos, p.collider, b.pos, b.collider, &mtv);
            if (collision)
            {
                p.pos += mtv;

                Vector2 normal = Vector2Normalize(mtv);
                float into_boxY = Vector2DotProduct(p.vel, normal);
                if (into_boxY < 0.0f)
                {
                    p.vel -= normal * into_boxY;
                }

            }
        }

    }


    for (Entity& e : angrybirds->birds)
    {
        e.collision = false;
        EntityUpdate(e, dt);
    }

    for (Entity& b : angrybirds->blocks)
    {
        b.collision = false;
        EntityUpdate(b, dt);
    }

    for (Entity& p : angrybirds->pigs)
    {
        p.collision = false;
        EntityUpdate(p, dt);
    }

    for (Entity& g : angrybirds->ground)
    {
        g.collision = false;
        EntityUpdate(g, dt);
    }

    std::vector<EntityHit> hitsBlocks = WorldDetectCollisions(angrybirds->blocks);
    WorldResolveCollisions(hitsBlocks);

    std::vector<EntityHit> hitsPigs = WorldDetectCollisions(angrybirds->pigs);
    WorldResolveCollisions(hitsPigs);

    std::vector<EntityHit> hitsBirds = WorldDetectCollisions(angrybirds->birds);
    WorldResolveCollisions(hitsBirds);
}

void AppDrawAngryBirds(const AngryBirds& angrybirds)
{
    ClearBackground(WHITE);

    DrawRectangle(240.0f, (float)GetScreenHeight() - 250.0f, 20.0f, 250.0f, BROWN);
    DrawCircleV({ 250.0f, (float)GetScreenHeight() - 250.0f }, 5.0f, BLACK);
	for (const Entity& g : angrybirds.ground)
	{
		DrawCollider(g.pos, g.collider, g.color);
	}

    for (const Entity& p : angrybirds.pigs)
    {
        DrawCollider(p.pos, p.collider, p.color);
    }

    for (const Entity& b : angrybirds.blocks)
    {
        DrawCollider(b.pos, b.collider, b.color);
    }

    for (const Entity& e : angrybirds.birds)
    {
        DrawCollider(e.pos, e.collider, e.color);
    }

    Vector2 slingshot_pos = { 250.0f, (float)GetScreenHeight() - 250.0f };
    Vector2 mouse_pos = GetMousePosition();
	float launch_length = Vector2Length(slingshot_pos - mouse_pos) / 100.0f;

	
}
