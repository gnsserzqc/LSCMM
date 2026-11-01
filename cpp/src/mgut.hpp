/**
 * @file mgut.hpp
 * @author fang
 * @brief mgut
 * @version 0.1
 * @date 2022-01-12
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef MGUT_ALL_HPP
#define MGUT_ALL_HPP

 /* core */
#include "core/Exception.hpp"
#include "core/GConst.hpp"
#include "core/GCmnFunc.hpp"
#include "core/GString.hpp"
#include "core/GSat.hpp"
#include "core/GTime.hpp"
#include "core/GType.hpp"
#include "core/GPos.hpp"

/* math */
#include "math/GVector.hpp"
#include "math/GMatrix.hpp"
#include "math/GMath.hpp"
#include "math/KF.hpp"

/* io */
#include "io/GIOBase.hpp"
#include "io/GObs.hpp"
#include "io/GNav.hpp"
#include "io/ConfReader.hpp"

/* manage */
#include "manage/GDS.hpp"

/* process */
#include "process/GProcess.hpp"
#include "process/GCA2P.hpp"
#include "process/GModel.hpp"
#include "process/GObsFilter.hpp"
#include "process/GWeight.hpp"
#include "process/GCombs.hpp"
#include "process/GTimeSync.hpp"
#include "process/GDeltaOp.hpp"
#include "process/GNablaOp.hpp"
#include "process/GDoubleOp.hpp"
#include "process/GGrav.hpp"
#include "process/GRecPC.hpp"
#include "process/GPrefitResidual.hpp"
#include "process/GAR.hpp"


#endif // !MGUT_ALL_HPP