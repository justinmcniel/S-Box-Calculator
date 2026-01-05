// The following code and algorithm were written by and designed by Justin McNiel
// This is a re-implementation of the original code (one of my first projects), now that I understand software design principles much better

#include <iostream>
#include <vector>
#include <cmath>
#include <cstring>

/// <summary>
/// Find an S-Box where any 1 bit change in input results in a 2 bit change in the output.
/// All S-Boxes are 1 to 1 (each output appears only once).
/// Note: This was based off of a misunderstanding of Claude Shannon's principle of the "strict avalanche criterion" which occured when I stumbled upon his theorem in my softmore year of highschool
/// </summary>
/// <param name="bitsize">The bitsize of the operand</param>
/// <returns>true if a S-Box is found that matches the criterion, false otherwise.</returns>
bool FindSBox(size_t bitsize);
typedef uint64_t data_t;

int main()
{
    for (size_t size = 2; size <= 32; size++)
    { // a 32 bit s-box is 16GB in size... I don't think we want to worry about larger with current computer hardware
        std::cout << "Calculating for a bitsize of " << size << "." << std::endl;
        if (!FindSBox(size))
        {
            std::cout << "Failed to find an S-Box to satisfy the criterion." << std::endl;
        }
    }
}

static size_t GetLen(size_t bitsize) { return std::pow(2, bitsize); }
size_t Count1s(data_t data);
bool IthSatisfiesCriterion(std::vector<data_t>* sbox, size_t bitsize, data_t i);
bool SatisfiesCriterion(std::vector<data_t>* sbox, size_t bitsize);

bool FindSBox(size_t bitsize)
{
    auto to_cleanup = std::vector<void**>();
    auto cleanup = [to_cleanup]()
        {
            for (size_t i = 0; i < to_cleanup.size(); i++)
            {
                delete* (to_cleanup[i]);
                *(to_cleanup[i]) = nullptr;
            }
        };

    auto len = GetLen(bitsize);
    auto sbox = new std::vector<data_t>(len, 0);
    to_cleanup.push_back((void**) & sbox);
    auto in_use = new std::vector<bool>(len, false);
    to_cleanup.push_back((void**)&in_use);

    auto output_masks = std::vector<data_t>();
    int num_of_masks = 0;
    for (int i = 0; i < bitsize-1; i++)
    {
        for (int j = i + 1; j < bitsize; j++)
        {
            output_masks.push_back((0b1 << i) | (0b1 << j));
            num_of_masks++;
        }
    }
    output_masks.push_back(0); // for padding when we fail to find a value for a position

    auto mask_indexes = new std::vector<int>(len, 0);
    to_cleanup.push_back((void**)&mask_indexes);

    auto base_indexes = new std::vector<size_t>(len, 0);
    to_cleanup.push_back((void**)&base_indexes);

    for (size_t i = 1; i < len; i++)
    {
        for (int j = 0; j < bitsize; j++)
        {
            auto tmp = i ^ (0b1 << j);
            if (tmp < i)
            {
                (*base_indexes)[i] = tmp;
            }
        }
    }

    bool should_increment = false;
    for (int i = 0; i < len; i++)
    {
        //increment over each item in the array, and use the first value that satisfies the criterion
        if (i > 0)
        {
            (*sbox)[i] = (*sbox)[(*base_indexes)[i]] ^ output_masks[(*mask_indexes)[i]];
        }

        while (
            ((i == 0 && (*sbox)[i] < len) || 
            (i > 0 && (*mask_indexes)[i] < num_of_masks)) && 
            
            ((*in_use)[(*sbox)[i]] || should_increment)
        )//242g
        {
            if (i == 0)
            {
                (*sbox)[i]++;
                std::cout << (float)(*sbox)[i] / (float)len * 100.0f << "% complete.\r";
            }
            else
            {
                (*mask_indexes)[i]++;
                (*sbox)[i] = (*sbox)[(*base_indexes)[i]] ^ output_masks[(*mask_indexes)[i]];
            }
            should_increment = false;
        }

        if ((i == 0 && (*sbox)[i] < len) || (i > 0 && IthSatisfiesCriterion(sbox, bitsize, i)))
        {
            (*in_use)[(*sbox)[i]] = true;
        }
        else
        {
            should_increment = true;

            if ((*mask_indexes)[i] >= num_of_masks || (i == 0 && (*sbox)[i] >= len)) // not a valid substitution
            {
                if(i == 0)
                {
                    cleanup();
                    return false;
                }
                (*sbox)[i] = 0;
                (*mask_indexes)[i] = 0;
                (*in_use)[(*sbox)[i-1]] = false;
                i -= 2; // go back to previous element and increment that to the next valid result, as there is no remaining valid results for this one
            }
            else
            {
                i--; //should go back and increment this current result to next valid result
            }
        }
    }

    if (SatisfiesCriterion(sbox, bitsize))
    {
        cleanup();
        return true;
    }
    
    cleanup();
    return false;
}

size_t Count1s(data_t data)
{
    size_t res = 0;
    while (data != 0)
    {
        res += data & 0b1;
        data >>= 1;
    }
    return res;
}

#define InputVariantMasks data_t mask = 0b1 << (bitsize - 1); mask != 0; mask >>= 1

bool IthSatisfiesCriterion(std::vector<data_t>* sbox, size_t bitsize, data_t i)
{
    auto output = (*sbox)[i];
    for (InputVariantMasks)
    {
        auto input_variant = i ^ mask;
        if (input_variant > i)
        { // we are not checking values beyond i
            continue;
        }

        auto output_variant = (*sbox)[input_variant];

        auto divergence = output ^ output_variant;
        if (Count1s(divergence) != 2)
        {
            return false;
        }
    }
    // it implicitly satisfies the criterion
    return true;
}

bool SatisfiesCriterion(std::vector<data_t>* sbox, size_t bitsize)
{
    auto len = GetLen(bitsize);

    for (data_t operand = 0; operand < len; operand++)
    {
        auto result = (*sbox)[operand];

        for (InputVariantMasks)
        {
            auto operand_variant = operand ^ mask;
            auto result_variant = (*sbox)[operand_variant];

            auto divergence = result ^ result_variant;
            if (Count1s(divergence) != 2)
            {
                return false;
            }
        }
    }

    return true;
}

