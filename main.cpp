#include <raylib.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <string>
#include <sstream>

const int Screen_width =700;
const int Screen_height=800;

int score=0;
int highscore=0;

int curr_level=1;
int drop_chance=80; //powerup drow chance

const std::string textures_path="assets/textures";
const std::string levels_path="assets/levels";

void load_highscore(){
    std::ifstream file("highscore.txt");
    if(file.is_open()){
        file>>highscore;
        file.close();
    }
    else highscore=0;
}

void save_highscore(){
    if(score>highscore){
        highscore=score;
        std::ofstream file("highscore.txt");
        if(file.is_open()){
            file<<highscore;
            file.close();
        }
    }
}

//assets link: https://petraheim.itch.io/breakout-pixelart
//used ChatGPT to split the assets

class Player{
    private:
        Color slider_color=DARKGRAY;
        float scale=1.5f;

        Texture2D curr_slider_tex;
        int current_size=0;

        Texture2D long_slider;
        Texture2D medium_slider;
        Texture2D small_slider;
        Rectangle slider={};

        float size_timer=0.0f;
    public:
        void temp_size(int new_size,float duration=10.0f){
            change_slider(new_size);
            size_timer=duration;
        }
        void change_slider(int new_size){
            //new_size is 1,2,3 depending on length
            if(new_size>3||new_size<1||new_size==current_size) return;
            current_size=new_size;

            if(new_size==1) curr_slider_tex=small_slider;
            else if(new_size==2) curr_slider_tex=medium_slider;
            else if(new_size==3) curr_slider_tex=long_slider;
            
            float center_x=slider.x+slider.width/2.0f;
            slider.width=curr_slider_tex.width*scale;
            slider.height=curr_slider_tex.height*scale;

            slider.x=center_x-slider.width/2.0f;
            if(slider.x<0) slider.x=0;
            else if(slider.x>Screen_width-slider.width) slider.x=Screen_width-slider.width;
        }
        Rectangle get_rec() const {return slider;}
        Player(){
            long_slider=LoadTexture((textures_path+"/long_slider.png").c_str());
            medium_slider=LoadTexture((textures_path+"/slider.png").c_str());
            small_slider=LoadTexture((textures_path+"/small_slider.png").c_str());

            if(long_slider.id==0) for(int i=0;i<5;i++) std::cerr<<"slider texture: "<<(textures_path+"/long_slider.png")<<" couldnt be opened or it doesnt exist\n";
            if(medium_slider.id==0) for(int i=0;i<5;i++) std::cerr<<"slider texture: "<<(textures_path+"/slider.png")<<" couldnt be opened or it doesnt exist\n";
            if(small_slider.id==0) for(int i=0;i<5;i++) std::cerr<<"slider texture: "<<(textures_path+"/small_slider.png")<<" couldnt be opened or it doesnt exist\n";

            curr_slider_tex=medium_slider;
            current_size=2;

            slider={
                Screen_width/2.0f-50,
                (float)(Screen_height-100),
                curr_slider_tex.width*scale,
                curr_slider_tex.height*scale
            };
        }
        void unload(){
            UnloadTexture(long_slider);
            UnloadTexture(medium_slider);
            UnloadTexture(small_slider);
        }
        void draw(){
            Rectangle src={
                0.0f,
                0.0f,
                (float)curr_slider_tex.width,
                (float)curr_slider_tex.height
            };
            DrawTexturePro(
                curr_slider_tex,
                src,
                slider,
                {0.0f,0.0f},
                0.0f,
                WHITE
            );
        }
        void update(){
            if(size_timer>0.0f){
                size_timer-=GetFrameTime();
                if(size_timer<=0.0f){
                    size_timer=0.0f;
                    change_slider(2);
                }
            }

           int mouse_x=GetMouseX()-slider.width/2;
           if(mouse_x>=Screen_width-slider.width) slider.x=Screen_width-slider.width;
           else if(mouse_x<=0) slider.x=0;
           else slider.x=mouse_x;
        }
        
};

//make a struct so I can place more blocks in a line
struct block{
    Rectangle rec;
    bool show;
    int color_idx;
    bool do_break;
    int curr_frame=0;
    int frame_cnt=0;
};

enum BlockType {
    E,//empty
    C,//cyan
    R,//red
    G,//green
    Y,//yellow
    P,//purple
    O,//orange
    B,//brown
    GR//gray
};

enum PowerupType{
    L,//adds 1 to the lives
    EX,//expand paddle for 10 sec
    SH,//shrink paddle for 10 sec
    AB,//add ball
    END
};

struct Powerup{
    int type=0;
    float x=0.0f;
    float y=0.0f;
};

class Blocks{
    private:
        //the block has 12 states
        const int frame_cnt=12;
        const int frame_speed=15;

        //store the blocks textures in a vector so we can iterate through them
        std::vector<Texture2D> breakable_textures;
        Texture2D gray_texture;
        float frame_width =0.0f;
        float frame_height=0.0f;

        unsigned int rows=0;
        unsigned int cols=0;

        //Blocks vector so we can draw,animate,etc for every block
        std::vector<block> blocks;
        //blocks types
        std::vector<std::vector<int>> level_map;
    public:
        std::vector<block>& get_blocks(){return blocks;}
        bool load_level_from_file(const std::string& file_path){
            std::ifstream file(file_path);
            if(!file.is_open()){
                for(int i=0;i<5;i++) std::cerr<<"level file: "<<file_path<<" couldnt be opened or it doesnt exist\n";
                return false;
            }

            std::vector<std::vector<int>> loaded_map;
            std::string line;

            //levels shouldnt be bigger than 20 cols
            while(std::getline(file,line)){
                if(line.empty()) continue;

                std::stringstream ss(line);
                std::vector<int> row;
                int val;

                while(ss>>val) row.push_back(val);
                if(!row.empty()) loaded_map.push_back(row); 
            }

            file.close();

            if(loaded_map.empty()){
                for(int i=0;i<5;i++) std::cerr<<"could load map from file\n";
                return false;
            }

            load_level(loaded_map);
            return true;
        }
        Blocks(){
            //load all textures and add them to the textures vec
            breakable_textures.push_back(LoadTexture((textures_path+"/cyan_block_particles.png").c_str()));   // 0 (CYAN - 1)
            breakable_textures.push_back(LoadTexture((textures_path+"/red_block_particles.png").c_str()));    // 1 (RED - 1)
            breakable_textures.push_back(LoadTexture((textures_path+"/green_block_particles.png").c_str()));  // 2 (GREEN - 1)
            breakable_textures.push_back(LoadTexture((textures_path+"/yellow_block_particles.png").c_str())); // 3 (YELLOW - 1)
            breakable_textures.push_back(LoadTexture((textures_path+"/purple_block_particles.png").c_str())); // 4 (PURPLE - 1)
            breakable_textures.push_back(LoadTexture((textures_path+"/orange_block_particles.png").c_str())); // 5 (ORANGE - 1)
            breakable_textures.push_back(LoadTexture((textures_path+"/brown_block_particles.png").c_str()));  // 6 (BROWN - 1)

            //gray blocks that dont break
            gray_texture = LoadTexture((textures_path + "/gray_blocks.png").c_str());

            //I use the first texture to load its width
            frame_width =(float)breakable_textures[0].width/frame_cnt;
            frame_height=(float)breakable_textures[0].height;
        }
        void load_level(const std::vector<std::vector<int>>& new_map){
            blocks.clear();
            level_map=new_map;

            rows=level_map.size();
            if(rows==0) {
                for(int i=0;i<5;i++) std::cerr<<"no rows,level might not be loaded or it doesnt exist\n";
                return;
            }

            cols=level_map[0].size();
            if(cols==0){
                for(int i=0;i<5;i++) std::cerr<<"no cols,level might not be loaded or it doesnt exist\n";
                return;
            }

            float empty_space=40.0f; //empty space left and right
            float available_width=Screen_width-2.0f*empty_space;
            float padding=4.0f;

            //block width based on cols and padding
            float max_block_width=(available_width-((cols-1)*padding))/(float)cols;
            float scale=std::min(1.8f,max_block_width/frame_width);

            float block_width=frame_width*scale;
            float block_height=frame_height*scale;            
            
            float total_width=cols*(block_width+padding)-padding;
            float start_x=(Screen_width-total_width)/2.0f;
            float start_y=60.0f;

            for(int r=0;r<rows;r++){
                for(int c=0;c<cols;c++){
                    int type=level_map[r][c];
                    if(type==E) continue;

                    block curr_block;
                    curr_block.rec={
                        start_x+c*(block_width+padding),
                        start_y+r*(block_height+padding),
                        block_width,
                        block_height
                    };
                    curr_block.show=true;
                    curr_block.do_break=false;
                    curr_block.curr_frame=0;
                    curr_block.frame_cnt=0;
                    curr_block.color_idx=type-1;
                    
                    blocks.push_back(curr_block);
                }
            }
        }
        void update(){
            for(auto& curr_block:blocks){
                //if we dont need to show the block
                //we dont show it...
                if(curr_block.show==false) continue;

                if(curr_block.do_break&&curr_block.color_idx!=(GR-1)){
                    curr_block.frame_cnt++;
                    if(curr_block.frame_cnt>=(60/frame_speed)){
                        curr_block.frame_cnt=0;
                        curr_block.curr_frame++;

                        //hide block after animation finishes
                        if(curr_block.curr_frame>=frame_cnt){
                            curr_block.show=false;
                        }
                    }
                }
            }
        }
        bool done(){
            for(auto& curr_block:blocks){
                if(curr_block.show==true&&curr_block.color_idx!=(GR-1))return false;
            }
            return true;
        }
        void draw(){
            for(const auto& b:blocks){
                if(b.show==false) continue;

                if(b.color_idx==(GR-1)){
                    Rectangle src={
                        0.0f,
                        0.0f,
                        frame_width,
                        frame_height
                    };
                    DrawTexturePro(
                        gray_texture,
                        src,
                        b.rec,
                        {0,0},
                        0.0f,
                        WHITE
                    );
                }
                else{
                    Rectangle src={
                        b.curr_frame*frame_width,
                        0.0f,
                        frame_width,
                        frame_height
                    };
                    DrawTexturePro(
                        breakable_textures[b.color_idx],
                        src,
                        b.rec,
                        {0,0},
                        0.0f,
                        WHITE
                    );
                }
            }
        }
        void unload(){
            for (auto& tex:breakable_textures) UnloadTexture(tex);
            UnloadTexture(gray_texture);
        }
        
};

struct Ball{
    Vector2 pos={
        Screen_width/2.0f,
        Screen_height-150
    };
    float speed_x=4.0f;
    float speed_y=-4.0f;
};

class Balls;

class Powerups{
    private:
        float radius=10.0f;
        float fall_speed=100.0f;
        Color colors[END]={RED,GREEN,PURPLE,ORANGE};
        std::vector<Powerup> powerups;
        // Color L_color =RED;
        // Color EX_color=GREEN;
        // Color SH_color=PURPLE;
        // Color AB_color=ORANGE;
    public:
        void spawn(Rectangle block_rec){
            if(GetRandomValue(1,100)>drop_chance) return;

            Powerup p;
            p.type=(PowerupType)GetRandomValue(0,END-1);
            p.x=block_rec.x+block_rec.width/2.0f;
            p.y=block_rec.y+block_rec.height/2.0f;
            powerups.push_back(p);
        }
        void update(float dt,Player& player,int& lives,Balls& balls);
        void draw(){
            for(const auto& powerup:powerups){
                DrawCircle(powerup.x,powerup.y,radius,colors[powerup.type]);
            }
        }
        void clear(){powerups.clear();}
};

class Balls{
    private:
        float radius;
        bool terminate=false;

        Texture2D ball_tex;
        float scale=3.0f;

        std::vector<Ball> balls;
        bool moving=false;

        void check_collision_with_slider(Ball& ball,const Player& player){
            Rectangle slider=player.get_rec();
            
            if(CheckCollisionCircleRec(ball.pos,radius,slider)&&ball.speed_y>0){
                ball.speed_y*=-1;
                ball.pos.y=slider.y-radius;

                float paddle_center=slider.x+slider.width/2.0f;
                float hit_offset=(ball.pos.x-paddle_center)/(slider.width/2.0f);

                //add a little bit of randomness
                float jitter=GetRandomValue(-5,5)/10.0f;
                ball.speed_x=(hit_offset*5.0f)+jitter;
            }
        }
        void check_collison_with_blocks(Ball& ball,Blocks& blocks,Powerups& powerup){
            for(auto& b:blocks.get_blocks()){
                if(!b.show||b.do_break) continue;

                if(CheckCollisionCircleRec(ball.pos,radius,b.rec)){
                    if(b.color_idx!=(GR-1)) {
                        b.do_break=true;
                        powerup.spawn(b.rec);
                        score+=5;
                        save_highscore();
                    }

                    //check which part of the block the ball has hit
                    float left  =(ball.pos.x+radius)-b.rec.x;
                    float right =(b.rec.x+b.rec.width)-ball.pos.x+radius;
                    float top   =(ball.pos.y+radius)-b.rec.y;
                    float bottom=(b.rec.y+b.rec.height)-ball.pos.y+radius;

                    float min_x=std::min(left,right);
                    float min_y=std::min(top,bottom);

                    if(min_x<min_y) ball.speed_x*=-1;
                    else ball.speed_y*=-1;

                    break;
                }
            }
        }
    public:
        void add_balls() {
            Ball new_ball1;
            Ball new_ball2;
            if (!balls.empty()) {
                new_ball1.pos=balls[0].pos;
                new_ball2.pos=balls[0].pos;
            }
            new_ball1.speed_x=(GetRandomValue(0,1)==0?-4.0f:4.0f);
            new_ball1.speed_y=-4.0f;

            new_ball2.speed_x=-new_ball1.speed_x;
            new_ball2.speed_y=-new_ball1.speed_y;

            balls.push_back(new_ball1);
            balls.push_back(new_ball2);
            moving=true;
        }
        Balls(){
            ball_tex=LoadTexture((textures_path+"/ball.png").c_str());
            radius=ball_tex.width/2.0f;
            reset();
        }
        void unload(){UnloadTexture(ball_tex);}
        void update(const Player& player,Blocks& blocks,Powerups& powerup){
            if(IsKeyPressed(KEY_SPACE)){
                moving=true;
            }
            for(size_t i=0;i<balls.size();){
                Ball& ball=balls[i];

                if(!moving){
                    //go along with the sliders x
                    ball.pos.x=player.get_rec().x+player.get_rec().width/2;
                    i++;
                }
                else{
                    //if the ball hits the side it changes the direction
                    if(ball.pos.x+radius>=Screen_width){
                        ball.speed_x*=-1;
                        ball.pos.x=Screen_width-radius;
                    } 
                    else if(ball.pos.x-radius<=0){
                        ball.speed_x*=-1;
                        ball.pos.x=0+radius;
                    }

                    if(ball.pos.y-radius<=0){
                        ball.speed_y*=-1;
                        ball.pos.y=radius;
                    }

                    check_collision_with_slider(ball,player);
                    check_collison_with_blocks(ball,blocks,powerup);

                    ball.pos.x+=ball.speed_x;
                    ball.pos.y+=ball.speed_y;

                    if(ball.pos.y-radius>=Screen_height) balls.erase(balls.begin()+i);
                    else i++;
                }
            }

            if(balls.empty()) terminate=true;
        }
        void draw(){
            Rectangle src={
                0.0f,
                0.0f,
                (float)ball_tex.width,
                (float)ball_tex.height
            };
            for(const auto& ball:balls){
                Rectangle dest={
                    ball.pos.x,
                    ball.pos.y,
                    radius*scale,
                    radius*scale
                };
                DrawTexturePro(
                    ball_tex,
                    src,
                    dest,
                    {radius,radius},
                    0.0f,
                    WHITE
                );
            }
            if(!moving){
                DrawText(
                    "Press SPACE to start",
                    Screen_width/2.0f-150,
                    Screen_height-250,
                    30,
                    WHITE
                );
            }
        }
        bool is_over(){return terminate;}

        void reset(){ 
            balls={Ball{}};
            moving=false;
            terminate=false;
        }
};

void Powerups::update(float dt,Player& player,int& lives,Balls& balls){
    for(size_t i=0; i<powerups.size();){
        powerups[i].y += fall_speed * dt;

        if(CheckCollisionCircleRec(
            {powerups[i].x, powerups[i].y},
            radius, player.get_rec()
        )){
            if(powerups[i].type == L) lives++;
            else if(powerups[i].type == EX) player.temp_size(3);
            else if(powerups[i].type == SH) player.temp_size(1);
            else if(powerups[i].type == AB) balls.add_balls();

            powerups.erase(powerups.begin()+i);
        }
        else if(powerups[i].y-radius > Screen_height){
            powerups.erase(powerups.begin()+i);
        }
        else{
            i++;
        }
    }
}

enum State{
    MENU,
    GAMEPLAY,
    GAMEOVER,
    WIN,
    TEST
};

int main(){
    InitWindow(Screen_width,Screen_height,"Arkanoid-clone");
    SetTargetFPS(60);

    Balls balls;
    Player player;
    Blocks blocks;
    Powerups powerup;

    std::string level_to_load_path=levels_path+"/level"+std::to_string(curr_level)+".txt";
    blocks.load_level_from_file(level_to_load_path);

    int lives=0;

    State curr_state=MENU;

    Rectangle return_button={Screen_width/2-150,Screen_height/2+100,300,60};

    load_highscore();

    while(!WindowShouldClose()){
        
        if(curr_state==TEST){
            BeginDrawing();
            ClearBackground(BLACK);
            powerup.draw();
            EndDrawing();
        }


        if(curr_state==GAMEPLAY){
            player.update();
            blocks.update();

            if(blocks.done()){
                curr_level++;
                level_to_load_path=levels_path+"/level"+std::to_string(curr_level)+".txt";

                balls.reset();
                powerup.clear();
                player.change_slider(2);
                if(!blocks.load_level_from_file(level_to_load_path)){
                    curr_state=WIN;
                }
            }


            balls.update(player,blocks,powerup);
            powerup.update(GetFrameTime(),player,lives,balls);
            if(balls.is_over()){
                lives--;
                balls.reset();
            }
            if(lives==0) curr_state=GAMEOVER;

            BeginDrawing();

            ClearBackground(BLACK);
            player.draw();
            blocks.draw();
            balls.draw();
            powerup.draw();

            DrawText(TextFormat("Lives: %i",lives),20,20,20,WHITE);
            DrawText(TextFormat("Score: %i",score),Screen_width-120,20,20,WHITE);

            EndDrawing();
        }
        if(curr_state==GAMEOVER){
            BeginDrawing();
            ClearBackground(BLACK);
            DrawText(
                "GAMEOVER",
                (Screen_width-MeasureText("GAMEOVER",50))/2,
                Screen_height/2-100,
                50,
                RED
            );
            Color return_button_color;
            if(CheckCollisionPointRec(GetMousePosition(),return_button)){
                return_button_color=DARKGRAY;
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) curr_state=MENU;
            }
            else return_button_color=GRAY;
            DrawRectangleRec(return_button,return_button_color);
            DrawText(
                "Return to menu",
                (Screen_width-MeasureText("Return to menu",30))/2,
                return_button.y+15,
                30,
                RAYWHITE
            );
            EndDrawing();
        }
        if(curr_state==MENU){
            Rectangle play_button={Screen_width/2-150,Screen_height/2,300,60};
            Color play_button_color;

            if(CheckCollisionPointRec(GetMousePosition(),play_button)){
                play_button_color=DARKGRAY;
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    curr_level=1;
                    level_to_load_path=levels_path+"/level"+std::to_string(curr_level)+".txt";
                    lives=3;
                    score=0;
                    balls.reset();
                    powerup.clear();
                    player.change_slider(2);
                    blocks.load_level_from_file(level_to_load_path);
                    curr_state=GAMEPLAY;
                }

            }
            else play_button_color=GRAY;

            BeginDrawing();
            ClearBackground(BLACK);

            DrawText(
                "ARKANOID",
                (Screen_width-MeasureText("ARKANOID",60))/2,
                180,
                60,
                RAYWHITE
            );

            DrawRectangleRec(play_button,play_button_color);
            DrawText(
                "Play",
                (Screen_width-MeasureText("Play",30))/2,
                play_button.y+15,
                30,
                RAYWHITE
            );

            DrawText(
                TextFormat("Highscore: %i",highscore),
                (Screen_width-MeasureText(TextFormat("Highscore: %i",highscore),25))/2,
                play_button.y+90,
                25,
                GOLD
            );

            EndDrawing();
        }
        if(curr_state==WIN){
            BeginDrawing();
            ClearBackground(BLACK);

            DrawText(
                "YOU WIN!",
                (Screen_width-MeasureText("YOU WIN!",50))/2,
                Screen_height/2-140,
                50,
                GREEN
            );

            DrawText(
                TextFormat("Final Score: %i",score),
                (Screen_width-MeasureText(TextFormat("Final Score: %i",score),30))/2,
                Screen_height/2-50,
                30,
                GOLD
            );

            Color return_button_color;
            if(CheckCollisionPointRec(GetMousePosition(),return_button)){
                return_button_color=DARKGRAY;
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) curr_state=MENU;
            }
            else return_button_color=GRAY;

            DrawRectangleRec(return_button,return_button_color);
            DrawText(
                "Return to menu",
                (Screen_width-MeasureText("Return to menu",30))/2,
                return_button.y+15,
                30,
                RAYWHITE
            );

            EndDrawing();
        }


    }

    blocks.unload();
    balls.unload();
    player.unload();

    CloseWindow();

    return 0;
}
