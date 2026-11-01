/**
 * @file Exception.hpp
 * @author fang
 * @brief Exception
 * @version 0.2
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_EXCEPTION_HPP
#define MGUT_EXCEPTION_HPP 

#include <string>
#include <vector>

namespace mgut
{
    // errorPosition
    struct ExcLoc
    {
        std::string fileName; // File
        size_t lineNum;       // rownumber

        // Constructor
        ExcLoc(const std::string& name, const unsigned long& num);
    };

    // Error message
    struct Exception
    {
        std::vector<ExcLoc> locations;  // Position
        std::vector<std::string> texts; // Description

        // Constructor
        Exception();
        Exception(const std::string& errorText);

        void addLocation(const ExcLoc& location);   // Add error location
        void addText(const std::string& errorText); // AddError message
        std::string what() const;                   // GetError message
    };

    
#define MGUT_THROW(exc) { exc.addLocation(ExcLoc(__FILE__, __LINE__));throw exc;}

}

namespace mgut
{
    
    using InvalidParameter = Exception;       
    using InvalidRequest = Exception;         
    using AccessException = Exception;        
    using IndexOutOfBounds = Exception;       
    using ConfigurationException = Exception; 
    using ObjectNotFound = Exception;         
    using ValueOutOfRange = Exception;        
    using GeometryException = Exception;      
    using NumberOfTypesMismatch = Exception;  
    using MatrixException = Exception;        
    using VectorException = Exception;        
    using ProcessingException = Exception;    
    using GFStreamError = Exception;          
    using StringException = Exception;        
    using InvalidSolver = Exception;          
    using InvaildProcess = Exception;         
}

#endif 