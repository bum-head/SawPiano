#include <stdio.h>
#include "../include/raylib.h"
#include <stdbool.h>
#include <math.h>

#define BUFFER_SIZE 4096
#define SAMPLE_RATE 48000
#define SEMITONE_RATIO 1.05946309436
#define NUMBER_OF_KEYS 12

typedef enum {KeyQ, KeyW, KeyE, KeyR, KeyT, KeyY, KeyU, KeyI, KeyO, KeyP, KeyA, KeyS} KeyNum;
struct KeyNote {
	bool active;
	bool valve;
	int frequency;
	float phase;
	float timePressed;
	float timeReleased;
	Rectangle Key;
	Color bColor;
};

static int waveFrequency = 440;
static int newWaveFrequency = 440;
static int waveIndex = 0;


static float Attack = 40;
static float Decay = 750;
static float Release = 1000;

static void SineCallback(void *framesOut, unsigned int frameCount);
static inline float clamp01(float value);
static void playKeys(struct KeyNote KeyArr[]);
static void DrawKeys(struct KeyNote keyArray[]);
static float Envelope(struct KeyNote);


int main()
{

	const int screenWidth = 1000;
	const int screenHeight = 562;
	float timer = 0;
	float frameTime = 0;
	bool exitRequested = false;
	bool exitConfirmed = false;
	bool ShowFPS = true;
	
	Color ButtonColor = RED;

	Rectangle PlayButton = {100, screenHeight/2, 40, 40};
	// Generation of the Keys 
	// -------------------------------------------------------
	struct KeyNote KeyArr[NUMBER_OF_KEYS] = {};
	for(int i = 0; i < NUMBER_OF_KEYS; i++){
		Rectangle Key = {PlayButton.x + i*(PlayButton.width+20),
						PlayButton.y,
						PlayButton.width, PlayButton.height};
		KeyArr[i].Key = Key;
		if(i!=0) KeyArr[i].frequency = waveFrequency*pow(SEMITONE_RATIO, i);
		else KeyArr[i].frequency = waveFrequency;
		KeyArr[i].active = false;
		KeyArr[i].valve = false;
		KeyArr[i].phase = 0.0f;
		KeyArr[i].bColor = ButtonColor;
	}

	

	InitWindow(screenWidth, screenHeight, "Synthesizer");
	InitAudioDevice();

	SetAudioStreamBufferSizeDefault(BUFFER_SIZE);
	float audioBuffer[BUFFER_SIZE] = {}; 
	float drawAudioBuffer[SAMPLE_RATE*8] = {};
	AudioStream audioStream = LoadAudioStream(SAMPLE_RATE, 32, 1);
	
	SetExitKey(KEY_NULL);
	SetTargetFPS(60);

	while(!exitConfirmed)
	{
		frameTime = GetFrameTime();
		timer += frameTime;

        //----------------------------------------------------------------------------------
		// Changing frequencies based on changes
		// ---------------------------------------------------------------------------------
        if (IsKeyDown(KEY_UP))
        {
            newWaveFrequency += 10;
            if (newWaveFrequency > 20480) newWaveFrequency = 20480;
			
			for(int i = 0; i < NUMBER_OF_KEYS; i++){
				if(i!=0) KeyArr[i].frequency = newWaveFrequency*pow(SEMITONE_RATIO, i);
				else KeyArr[i].frequency = newWaveFrequency;
			}
        }

        if (IsKeyDown(KEY_DOWN))
        {
            newWaveFrequency -= 10;
            if (newWaveFrequency < 20) newWaveFrequency = 20;
			
			for(int i = 0; i < NUMBER_OF_KEYS; i++){
				if(i!=0) KeyArr[i].frequency = newWaveFrequency*pow(SEMITONE_RATIO, i);
				else KeyArr[i].frequency = newWaveFrequency;
			}
        }

		// NOTE: We dont need this anymore as we have more than one sound
		// // ----------------------------------------------------------------------------
		// // Setting Stream Callback
		// // ----------------------------------------------------------------------------
		// if (IsKeyPressed(KEY_SPACE)) SetAudioStreamCallback(audioStream, SineCallback);

		
		// ------------------------------------------------------------------------
		// Exit window confirmation screen
		// ------------------------------------------------------------------------
		if (WindowShouldClose() || IsKeyPressed(KEY_ESCAPE)) exitRequested = true;
		if (exitRequested)
		{
			// Display a screen for the user for to save the progress 

			if (IsKeyPressed(KEY_Y)) exitConfirmed = true;
			if (IsKeyPressed(KEY_N)) exitRequested = false;
		}

		if(IsKeyPressed(KEY_SPACE)) PlayAudioStream(audioStream);
		if(IsKeyPressed(KEY_TAB)) PauseAudioStream(audioStream);
		// -------------------------------
		// Playing of keys
		// -------------------------------
		playKeys(KeyArr);

		// --------------------------------------------------
		// Since using only one callback doesnt work, we are
		// using a 'custom' loop to decide the buffer content
		// --------------------------------------------------
		if(IsAudioStreamProcessed(audioStream))
		{
			const float maxAplitude = 0.3;
			for(int i = 0; i < BUFFER_SIZE; i++)
			{
				audioBuffer[i] = 0;
				for(int j = 0; j < NUMBER_OF_KEYS; j++)
				{
					if(!KeyArr[j].active) 
					{	
						KeyArr[j].valve = true;
						
						if(KeyArr[j].timePressed != 0)
						{
							KeyArr[j].timeReleased +=  frameTime;
						}
						if(KeyArr[j].timeReleased >= Release) 
						{
							KeyArr[j].timePressed = 0;
							KeyArr[j].timeReleased = 0;
						}
						//continue;
					}
					
					if(KeyArr[j].active)
					{
						if(KeyArr[j].valve) 
						{	
							KeyArr[j].timePressed = 0;
							KeyArr[j].valve = false;
						}
						KeyArr[j].timePressed += frameTime;
						KeyArr[j].timeReleased = 0;
					}
					float amplitude = Envelope(KeyArr[j]);

					// For Sine wave
					audioBuffer[i] += sinf(KeyArr[j].phase) * amplitude;
					KeyArr[j].phase += 2*PI*KeyArr[j].frequency/SAMPLE_RATE;
					if(KeyArr[j].phase > 2*PI) KeyArr[j].phase -= 2*PI;

					// For Saw wave
					// audioBuffer[i] += KeyArr[j].phase * amplitude;
					// KeyArr[j].phase += 2*PI*KeyArr[j].frequency/SAMPLE_RATE;
					// if(KeyArr[j].phase > 2*PI) KeyArr[j].phase -= 2*PI; // Look out for this
				}
				audioBuffer[i] *= maxAplitude;	
			}
			// Save the samples for drawing
			for(int i = 0; i < SAMPLE_RATE*8 - BUFFER_SIZE; i++) {drawAudioBuffer[i] = drawAudioBuffer[i + BUFFER_SIZE];}
			for(int i = 0; i < BUFFER_SIZE; i++) {drawAudioBuffer[SAMPLE_RATE*8 - BUFFER_SIZE + i] = audioBuffer[i];}
			UpdateAudioStream(audioStream, audioBuffer, BUFFER_SIZE);
		}
		
		
		BeginDrawing();
			ClearBackground(LIGHTGRAY);
		
			// This is the header bar or whatever its called
			// -------------------------------------------------------
			// I will not implement this now.
			// DrawRectangle(0, 0, screenWidth, 20, BLACK); 

			// // The play button with a number that displays the current frequency
			// DrawRectangleRec(PlayButton, ButtonColor);
			// DrawRectangleLinesEx(PlayButton, 2, MAROON);
			// DrawText(TextFormat("%i Hz", newWaveFrequency), PlayButton.x, PlayButton.y+PlayButton.height, 10, BLACK);

			DrawKeys(KeyArr);

			// Draw the buffer/total audio here
			for(int i = 0; i < (screenWidth/2 + screenWidth/4); i++)
			{
				Vector2 startPos = {screenWidth/8 + i, 250 - 50*drawAudioBuffer[SAMPLE_RATE*8 - SAMPLE_RATE*8/100 + i*(SAMPLE_RATE*8)/100/screenWidth]};
				Vector2 endPos = {screenWidth/8 + i + 1, 250 - 50*drawAudioBuffer[SAMPLE_RATE*8 - SAMPLE_RATE*8/100 + (i + 1)*(SAMPLE_RATE*8)/100/screenWidth]};
				DrawLineV(startPos, endPos, BLUE);
			}

			if (ShowFPS) DrawFPS(10, 10);
			if (exitRequested) 
			{
				DrawRectangleGradientV(0, screenHeight/4, screenWidth, screenHeight/2, BLACK, MAROON);
				DrawText("Do you really want to Quit?\n\nYes[Y]\tNo[N]", 40, screenHeight/4 + 20, 20, RAYWHITE);
			}
		EndDrawing();
		

	}
    UnloadAudioStream(audioStream);  
    CloseAudioDevice();     // Close audio device

    CloseWindow();          // Close window and OpenGL context

	return 0;
}

static inline float clamp01(float value)
{
	if(value>1) return 1;
	else if(value<0) return 0;
	else return value; 
}

static void DrawKeys(struct KeyNote keyArray[])
{

	for (int i = 0; i < NUMBER_OF_KEYS; i++)
	{
			DrawRectangleRec(keyArray[i].Key, keyArray[i].bColor);
			DrawRectangleLinesEx(keyArray[i].Key, 2, MAROON);
			DrawText(TextFormat("%i Hz", keyArray[i].frequency), keyArray[i].Key.x, keyArray[i].Key.y+keyArray[i].Key.height, 10, BLACK);
	}

}

static float Envelope(struct KeyNote KeyArrNote)
{
		
	// attack
	float value = clamp01(KeyArrNote.timePressed/Attack);

	// decay
	float decayTimer = fmax(0.0, KeyArrNote.timePressed - Attack) + KeyArrNote.timeReleased;	
	value *= clamp01(1 - decayTimer/Decay);

	//release
	value *= clamp01(1 - KeyArrNote.timeReleased/Release);

	return value;
}

static void playKeys(struct KeyNote KeyArr[])
{
	
		if (IsKeyDown(KEY_Q)){
			KeyArr[KeyQ].active = true;
			KeyArr[KeyQ].bColor = MAROON;
		}
		else {
			KeyArr[KeyQ].active = false;
			KeyArr[KeyQ].bColor = RED;
		}
		if(IsKeyDown(KEY_W)){
			KeyArr[KeyW].active = true;
			KeyArr[KeyW].bColor = MAROON;
		}
		else {
			KeyArr[KeyW].active = false;
			KeyArr[KeyW].bColor = RED;
		}
		if (IsKeyDown(KEY_E)){
			KeyArr[KeyE].active = true;
			KeyArr[KeyE].bColor = MAROON;
		}
		else {
			KeyArr[KeyE].active = false;
			KeyArr[KeyE].bColor = RED;
		}
		if(IsKeyDown(KEY_R)){
			KeyArr[KeyR].active = true;
			KeyArr[KeyR].bColor = MAROON;
		}
		else {
			KeyArr[KeyR].active = false;
			KeyArr[KeyR].bColor = RED;
		}
		if (IsKeyDown(KEY_T)){
			KeyArr[KeyT].active = true;
			KeyArr[KeyT].bColor = MAROON;
		}
		else {
			KeyArr[KeyT].active = false;
			KeyArr[KeyT].bColor = RED;
		}
		if(IsKeyDown(KEY_Y)){
			KeyArr[KeyY].active = true;
			KeyArr[KeyY].bColor = MAROON;
		}
		else {
			KeyArr[KeyY].active = false;
			KeyArr[KeyY].bColor = RED;
		}
		if (IsKeyDown(KEY_U)){
			KeyArr[KeyU].active = true;
			KeyArr[KeyU].bColor = MAROON;
		}
		else {
			KeyArr[KeyU].active = false;
			KeyArr[KeyU].bColor = RED;
		}
		if(IsKeyDown(KEY_I)){
			KeyArr[KeyI].active = true;
			KeyArr[KeyI].bColor = MAROON;
		}
		else {
			KeyArr[KeyI].active = false;
			KeyArr[KeyI].bColor = RED;
		}
		if (IsKeyDown(KEY_O)){
			KeyArr[KeyO].active = true;
			KeyArr[KeyO].bColor = MAROON;
		}
		else {
			KeyArr[KeyO].active = false;
			KeyArr[KeyO].bColor = RED;
		}
		if(IsKeyDown(KEY_P)){
			KeyArr[KeyP].active = true;
			KeyArr[KeyP].bColor = MAROON;
		}
		else {
			KeyArr[KeyP].active = false;
			KeyArr[KeyP].bColor = RED;
		}
		if (IsKeyDown(KEY_A)){
			KeyArr[KeyA].active = true;
			KeyArr[KeyA].bColor = MAROON;
		}
		else {
			KeyArr[KeyA].active = false;
			KeyArr[KeyA].bColor = RED;
		}
		if(IsKeyDown(KEY_S)){
			KeyArr[KeyS].active = true;
			KeyArr[KeyS].bColor = MAROON;
		}
		else {
			KeyArr[KeyS].active = false;
			KeyArr[KeyS].bColor = RED;
		}

}


static void SineCallback(void *framesOut, unsigned int frameCount)
{
	int wavelength = SAMPLE_RATE/waveFrequency;
	
	for (int i = 0; i < frameCount; i++)
	{
		((float *)framesOut)[i] = sin(2*PI*waveIndex/wavelength);
		waveIndex++;

		if (waveIndex >= wavelength)
		{
			waveFrequency = newWaveFrequency;
			waveIndex = 0;
		}
	}

}
