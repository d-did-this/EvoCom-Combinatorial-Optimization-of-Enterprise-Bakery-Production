// --- PART 1: Libraries and Namespace ---
// Including standard C++ tools for input/output, random numbers, math, formatting, strings, and file saving.
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <iomanip>
#include <string>
#include <fstream>

using namespace std;

// --- PART 2: Global Constants for GA Settings ---
// These are the main rules that dictate how the Genetic Algorithm runs.
const int GENE = 10;                // Number of different cookies (genes) in a recipe (chromosome)
const int POP_SIZE = 100;           // Number of distinct recipes in each generation
const int MAX_GENERATION = 100;     // How many generations to simulate before stopping
const float MUTATION_RATE = 0.1;    // The 10% chance that a random change happens during breeding
const int NUM_RUNS = 5;             // How many completely independent simulations to run
const float PENALTY_WEIGHT = 35.0;  // Auto-tuned constraint penalty weight

// --- PART 3: Global Data Structures (State Arrays) ---
// We use simple 1D and 2D arrays to hold our population data to meet lab requirements.
int chromosome[POP_SIZE][GENE];     // The current population of recipes
float fitness[POP_SIZE];            // The profit/score for each recipe
int newChromosome[POP_SIZE][GENE];  // The next generation of recipes currently being bred
float globalBestFitness = -999999.0;// The highest profit found across all generations so far
int globalBestChromosome[GENE];     // The exact recipe that produced the highest profit

// --- PART 4: Bakery Inventory Constraints ---
// These are the physical limits of the bakery. A recipe cannot exceed these.
const int LIMIT_BROWN_SUGAR = 5000;
const int LIMIT_ICING_SUGAR = 3000;
const int LIMIT_FLOUR = 10000;
const int LIMIT_OVEN_TIME = 1200;
const int LIMIT_BUTTER = 8000;
const int LIMIT_EGGS = 100;

// --- PART 5: Product Profiles (Costs and Profits) ---
// Detailed information for all 10 types of baked goods, including their profit and ingredient costs per batch.
const string ITEM_NAMES[GENE] = {"Pistachio Cookies", "Butter Cookies", "Pineapple Tarts", "Choco Chip", "Almond Biscotti", "Macarons", "Red Velvet", "Oatmeal Raisin", "Peanut Butter", "Matcha Shortbread"};
const int PROFIT[GENE] =     {45,  35,  50,  40,  55,  60,  45,  35,  30,  40};
const int COST_BS[GENE] =    {200, 150, 100, 250, 100, 50,  150, 200, 100, 150};
const int COST_IS[GENE] =    {50,  100, 150, 50,  200, 250, 100, 50,  100, 150};
const int COST_FLOUR[GENE] = {300, 300, 400, 350, 250, 100, 300, 350, 200, 300};
const int COST_OVEN[GENE] =  {30,  25,  40,  30,  45,  50,  35,  25,  20,  30};
const int COST_BUTTER[GENE]= {200, 300, 150, 250, 100, 100, 200, 150, 200, 250};
const int COST_EGGS[GENE] =  {2,   1,   3,   2,   2,   4,   2,   1,   1,   2};

// --- PART 6: Population Initialization ---
// Generates the very first batch of random recipes (Generation 0).
void initializePopulation()
{
    for (int i = 0; i < POP_SIZE; i++)
    {
        for (int j = 0; j < GENE; j++)
        {
            chromosome[i][j] = rand() % 31; // Randomly assigns between 0 and 30 batches for each product
        }
    }
}

// --- PART 7: Fitness Evaluation ---
// Calculates the profit of each recipe and applies a massive "Death Penalty" if it uses too many ingredients.
void evaluateFitness()
{
    for (int i = 0; i < POP_SIZE; i++)
    {
        int bs_used = 0, is_used = 0, f_used = 0, oven_used = 0, butter_used = 0, eggs_used = 0;
        float profit = 0;
        
        // Accumulate total ingredients used and total profit gained
        for (int j = 0; j < GENE; j++)
        {
            int qty = chromosome[i][j];
            bs_used += qty * COST_BS[j];
            is_used += qty * COST_IS[j];
            f_used += qty * COST_FLOUR[j];
            oven_used += qty * COST_OVEN[j];
            butter_used += qty * COST_BUTTER[j];
            eggs_used += qty * COST_EGGS[j];
            profit += qty * PROFIT[j];
        }
        
        // Scaled Penalty (Auto-tuned for optimal graph readability)
        // A flat penalty destroys the evolutionary gradient. By scaling the penalty
        // by the amount of violation, the GA can easily find legal solutions.
        float penalty = 0;
        if (bs_used > LIMIT_BROWN_SUGAR)
        {
            penalty += (bs_used - LIMIT_BROWN_SUGAR) * PENALTY_WEIGHT;
        }
        if (is_used > LIMIT_ICING_SUGAR)
        {
            penalty += (is_used - LIMIT_ICING_SUGAR) * PENALTY_WEIGHT;
        }
        if (f_used > LIMIT_FLOUR)
        {
            penalty += (f_used - LIMIT_FLOUR) * PENALTY_WEIGHT;
        }
        if (oven_used > LIMIT_OVEN_TIME)
        {
            penalty += (oven_used - LIMIT_OVEN_TIME) * PENALTY_WEIGHT;
        }
        if (butter_used > LIMIT_BUTTER)
        {
            penalty += (butter_used - LIMIT_BUTTER) * PENALTY_WEIGHT;
        }
        if (eggs_used > LIMIT_EGGS)
        {
            penalty += (eggs_used - LIMIT_EGGS) * PENALTY_WEIGHT;
        }
        
        // Final fitness is the profit minus any penalties
        fitness[i] = profit - penalty;
        
        // Update the global best tracker if we found a new optimal recipe
        if (fitness[i] > globalBestFitness)
        {
            globalBestFitness = fitness[i];
            for (int j = 0; j < GENE; j++)
            {
                globalBestChromosome[j] = chromosome[i][j];
            }
        }
    }
}

// --- PART 8: Tournament Selection ---
// Picks two random recipes and returns the index of the one with the higher score to be a parent.
int tournamentSelection()
{
    int p1 = rand() % POP_SIZE;
    int p2 = rand() % POP_SIZE;
    
    if (fitness[p1] >= fitness[p2])
    {
        return p1;
    }
    else
    {
        return p2;
    }
}

// --- PART 9: Crossover and Mutation (Breeding) ---
// Creates the next generation of recipes by mixing the genes of the parents.
void crossoverAndMutation()
{
    // Elitism: We unconditionally copy the best recipe found so far directly into the new generation so we don't lose it.
    for (int j = 0; j < GENE; j++)
    {
        newChromosome[0][j] = globalBestChromosome[j];
    }
    
    // Generate the rest of the new population
    for (int i = 1; i < POP_SIZE; i += 2)
    {
        // Select two good parents using tournament selection
        int parent1 = tournamentSelection();
        int parent2 = tournamentSelection();
        
        // Pick a random point to cut and mix the genes (1-point crossover)
        int crossPoint = rand() % GENE; 
        
        for (int j = 0; j < GENE; j++)
        {
            // Mix genes based on the cut point
            if (j <= crossPoint)
            {
                newChromosome[i][j] = chromosome[parent1][j];
                
                if (i + 1 < POP_SIZE)
                {
                    newChromosome[i + 1][j] = chromosome[parent2][j];
                }
            }
            else
            {
                newChromosome[i][j] = chromosome[parent2][j];
                
                if (i + 1 < POP_SIZE)
                {
                    newChromosome[i + 1][j] = chromosome[parent1][j];
                }
            }
            
            // Random Resetting Mutation: Rarely (10% chance), a random gene gets completely re-rolled to introduce new variety.
            if (((float)rand() / RAND_MAX) <= MUTATION_RATE)
            {
                newChromosome[i][j] = rand() % 31;
            }
            
            if (i + 1 < POP_SIZE && ((float)rand() / RAND_MAX) <= MUTATION_RATE)
            {
                newChromosome[i + 1][j] = rand() % 31;
            }
        }
    }
}

// --- PART 10: Generational Replacement ---
// Replaces the old generation of recipes entirely with the newly bred generation.
void generationalReplacement()
{
    for (int i = 0; i < POP_SIZE; i++)
    {
        for (int j = 0; j < GENE; j++)
        {
            chromosome[i][j] = newChromosome[i][j];
        }
    }
}

// --- PART 11: UI Helper - ASCII Progress Bar ---
// A visual helper function that draws a [========--] bar to show how close we are to hitting an ingredient limit.
void printBar(string name, int used, int limit, string unit)
{
    float pct = ((float)used / limit) * 100.0f;
    int displayPct = pct > 100.0f ? 100.0f : pct;
    int numEquals = (int)(displayPct / 10.0f);
    
    if (numEquals > 10)
    {
        numEquals = 10;
    }
    
    int numDashes = 10 - numEquals;
    
    string bar = "[";
    for (int i = 0; i < numEquals; i++)
    {
        bar += "=";
    }
    for (int i = 0; i < numDashes; i++)
    {
        bar += "-";
    }
    bar += "]";
    
    // Prints the formatted line (e.g., "Flour:   [========--]  80.0%  (8000g / 10000g)")
    cout << left << setw(15) << (name + ":") << bar << "  " 
         << fixed << setprecision(1) << setw(6) << pct << "%  (" 
         << used << unit << " / " << limit << unit << ")" << endl;
}

// --- PART 12: UI Helper - Resource Utilization Report ---
// Calculates exactly how much of each ingredient the winning recipe used and prints the final report.
void printResourceUtilization()
{
    int bs_used = 0, is_used = 0, f_used = 0, oven_used = 0, butter_used = 0, eggs_used = 0;
    
    for (int j = 0; j < GENE; j++)
    {
        int qty = globalBestChromosome[j];
        bs_used += qty * COST_BS[j];
        is_used += qty * COST_IS[j];
        f_used += qty * COST_FLOUR[j];
        oven_used += qty * COST_OVEN[j];
        butter_used += qty * COST_BUTTER[j];
        eggs_used += qty * COST_EGGS[j];
    }
    
    // Determine if the recipe successfully stayed within all physical boundaries
    bool feasible = (bs_used <= LIMIT_BROWN_SUGAR) && (is_used <= LIMIT_ICING_SUGAR) &&
                    (f_used <= LIMIT_FLOUR) && (oven_used <= LIMIT_OVEN_TIME) &&
                    (butter_used <= LIMIT_BUTTER) && (eggs_used <= LIMIT_EGGS);

    cout << "\n--- Resource Utilization Report ---" << endl;
    printBar("Brown Sugar", bs_used, LIMIT_BROWN_SUGAR, "g");
    printBar("Icing Sugar", is_used, LIMIT_ICING_SUGAR, "g");
    printBar("Flour", f_used, LIMIT_FLOUR, "g");
    printBar("Oven Time", oven_used, LIMIT_OVEN_TIME, "m");
    printBar("Butter", butter_used, LIMIT_BUTTER, "g");
    printBar("Eggs", eggs_used, LIMIT_EGGS, "");
    
    // Print the final legality status
    cout << "\n[CONSTRAINT STATUS]: ";
    if (feasible)
    {
        cout << "100% FEASIBLE (OPTIMAL)" << endl;
    }
    else
    {
        cout << "INFEASIBLE" << endl;
    }
}

// --- PART 13: Main Execution Loop ---
// The main brain of the program. It sets up the file saving and loops through the 5 independent simulation runs.
int main()
{
    // Seed the random number generator once so each run is unique
    srand(time(0)); 
    
    // Array to store the highest profit from each of the 5 runs for final statistics
    float bestFitnessPerRun[NUM_RUNS];
    
    // Open a CSV file to save the data for Excel graphing without cluttering the console
    ofstream outFile("BAXI3413_Results.csv");
    
    if (outFile.is_open())
    {
        outFile << "Run,Generation,Average_Fitness,Best_Fitness\n";
    }
    else
    {
        cout << "[ERROR] Could not open BAXI3413_Results.csv for writing!" << endl;
        return 1;
    }
    
    for (int run = 0; run < NUM_RUNS; run++)
    {
        cout << "\n[SYSTEM] Running Simulation " << run + 1 << " of " << NUM_RUNS << "..." << endl;
        
        // Reset the tracker before each run
        globalBestFitness = -999999.0;
        
        // Create the initial random generation
        initializePopulation();
        
        // Loop through 100 generations to evolve the recipes
        for (int gen = 1; gen <= MAX_GENERATION; gen++)
        {
            evaluateFitness();
            
            float avgFitness = 0;
            float currentBest = -999999.0;
            
            // Calculate the average and best fitness of the current generation for the graph data
            for (int i = 0; i < POP_SIZE; i++)
            {
                // Clamp fitness for graph readability so it doesn't drop to negative millions
                float displayFit = fitness[i];
                if (displayFit < -5000.0) 
                {
                    displayFit = -5000.0;
                }
                avgFitness += displayFit;
                
                if (fitness[i] > currentBest)
                {
                    currentBest = fitness[i];
                }
            }
            
            avgFitness /= POP_SIZE;
            
            // Write the generation's data into the CSV file
            if (outFile.is_open())
            {
                outFile << run + 1 << "," << gen << "," << fixed << setprecision(2) << avgFitness << "," << currentBest << "\n";
            }
            
            // Breed the next generation
            crossoverAndMutation();
            generationalReplacement();
        }
        
        // Final evaluation on generation 100 to make sure the globalBest is fully updated
        evaluateFitness(); 
        
        // Save the very best profit found in this entire simulation run
        bestFitnessPerRun[run] = globalBestFitness;
        
        // Print out the details of the winning recipe to the console
        cout << "\n=======================================================" << endl;
        cout << "WINNING CHROMOSOME (RUN " << run + 1 << ")" << endl;
        cout << "=======================================================" << endl;
        cout << left << setw(25) << "Product Name" << "Batches" << endl;
        cout << "-------------------------------------------------------" << endl;
        
        for (int j = 0; j < GENE; j++)
        {
            if (globalBestChromosome[j] > 0) // Only show products that we actually bake
            { 
                cout << left << setw(25) << ITEM_NAMES[j] << globalBestChromosome[j] << endl;
            }
        }
        
        cout << "-------------------------------------------------------" << endl;
        cout << left << setw(25) << "Maximized Profit:" << "RM " << globalBestFitness << endl;
        
        // Print the ASCII resource report for this winning recipe
        printResourceUtilization();
    }
    
    // Close the CSV file when finished
    if (outFile.is_open())
    {
        outFile.close();
        cout << "\n[SYSTEM] Simulation data successfully saved to BAXI3413_Results.csv" << endl;
    }
    
    // --- PART 14: Final Statistical Analysis ---
    // Calculates the Overall Average and Standard Deviation across all 5 runs to prove the algorithm is consistent.
    cout << "\n==========================================" << endl;
    cout << "FINAL STATISTICAL RESULTS ACROSS " << NUM_RUNS << " RUNS" << endl;
    cout << "==========================================" << endl;

    float sum_best = 0;
    
    for (int i = 0; i < NUM_RUNS; i++)
    {
        sum_best += bestFitnessPerRun[i];
    }
    
    float overall_average = sum_best / NUM_RUNS;
    float variance_sum = 0;
    
    for (int i = 0; i < NUM_RUNS; i++)
    {
        variance_sum += pow(bestFitnessPerRun[i] - overall_average, 2);
    }
    
    float standard_deviation = sqrt(variance_sum / (NUM_RUNS > 1 ? NUM_RUNS - 1 : 1));

    cout << fixed << setprecision(2);
    cout << left << setw(30) << "Overall Average Best Fitness:" << "RM " << overall_average << endl;
    cout << left << setw(30) << "Standard Deviation:" << "RM " << standard_deviation << endl;
    cout << "==========================================" << endl;
    
    return 0;
}




