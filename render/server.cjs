'use strict';
if (!process.env.TADC_CODE) throw Error('Set a private 16-digit hexadecimal TADC_CODE');
require('../gateway.cjs')({folder:__dirname, interval:40, pauseEmpty:true});
